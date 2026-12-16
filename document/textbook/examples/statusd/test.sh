#!/usr/bin/env bash
# statusd 集成测试：
#   用例 1：发 30 帧，杀掉 monitor 模拟断网，再发 20 帧，重起 monitor，
#           核对补发的 seq 31 到 50 带 resent 标记，无重复，统计正确。
#   用例 2：ulimit -f 2 让日志写不进，核对 file_errors 增长且进程没死。
# 通过打印 ok，失败打印 FAIL 并退出码 1。
set -u
cd "$(dirname "$0")"

WORK=$(mktemp -d) || exit 1
PTLOG=$WORK/socat.log
fail=0

SOCAT_PID=
MON1_PID=
MON2_PID=
COL_PID=
UL_PID=

cleanup() {
    for pid in "$UL_PID" "$COL_PID" "$MON2_PID" "$MON1_PID" "$SOCAT_PID"; do
        [ -n "$pid" ] && kill -9 "$pid" 2>/dev/null
    done
    rm -rf -- "${WORK:?}"
}
trap cleanup EXIT
trap 'exit 1' INT TERM

# expect 名字 期望值 实际值：不相等就记一次失败。
expect() {
    if [ "$2" != "$3" ]; then
        echo "FAIL: $1"
        echo "  期望: $2"
        echo "  实际: $3"
        fail=1
    fi
}

# 测试要用的发送端在单元 B 的 serial 目录里，没编就编一个。
if [ ! -x ../serial/serial_tx ]; then
    make -C ../serial serial_tx >/dev/null || exit 1
fi

socat -d -d pty,raw,echo=0 pty,raw,echo=0 2>"$PTLOG" &
SOCAT_PID=$!
sleep 1
RX=$(sed -n 's/.*N PTY is \(.*\)/\1/p' "$PTLOG" | sed -n 1p)
TX=$(sed -n 's/.*N PTY is \(.*\)/\1/p' "$PTLOG" | sed -n 2p)
if [ -z "$RX" ] || [ -z "$TX" ]; then
    echo "FAIL: 从 socat 日志解析不出 pty 路径"
    exit 1
fi

# ---------- 用例 1：断网、补发、统计 ----------
PORT=18731
./monitor "$PORT" >"$WORK/mon1.log" 2>/dev/null &
MON1_PID=$!
sleep 0.3
kill -0 "$MON1_PID" || exit 1
./collector "$RX" --port "$PORT" --log "$WORK/statusd.log" \
    >"$WORK/collector.out" 2>&1 &
COL_PID=$!
sleep 0.3
../serial/serial_tx "$TX" --count 30 --split 6 --delay 5
sleep 1

kill -TERM "$MON1_PID"        # 模拟断网
wait "$MON1_PID" 2>/dev/null
MON1_PID=
../serial/serial_tx "$TX" --count 20 --split 6 --delay 5
sleep 1
kill -USR1 "$COL_PID" || exit 1
sleep 0.5
expect "在线查询" "live received=50 logged=50 pending=20 dropped=0" "$(grep '^live ' "$WORK/collector.out")"

./monitor "$PORT" >"$WORK/mon2.log" 2>/dev/null &
MON2_PID=$!
sleep 4                        # 等重连和补发

kill -TERM "$COL_PID"
wait "$COL_PID" 2>/dev/null
COL_RC=$?
COL_PID=

# 收到的序号：第一段 1 到 30，第二段 31 到 50 且都带 resent。
SEQ1=$(sed -n 's/^recv seq=\([0-9]*\) .*/\1/p' "$WORK/mon1.log" | tr '\n' ' ')
SEQ2=$(sed -n 's/^recv seq=\([0-9]*\) .*resent.*/\1/p' "$WORK/mon2.log" | tr '\n' ' ')
WANT1=""
WANT2=""
i=1
while [ $i -le 50 ]; do
    if [ $i -le 30 ]; then
        WANT1="$WANT1$i "
    else
        WANT2="$WANT2$i "
    fi
    i=$((i + 1))
done
expect "monitor 第一段序号 1 到 30" "$WANT1" "$SEQ1"
expect "monitor 第二段补发序号 31 到 50" "$WANT2" "$SEQ2"

# 第二段每一行都要有 resent 标记。
N2=$(grep -c '^recv ' "$WORK/mon2.log")
NR2=$(grep -c '^recv .*resent=1' "$WORK/mon2.log")
expect "补发行都带 resent 标记" "$N2" "$NR2"

# 全程无重复：两段拼起来正好 1 到 50。
NALL=$( { cat "$WORK/mon1.log" "$WORK/mon2.log" |
    sed -n 's/^recv seq=\([0-9]*\) .*/\1/p'; } | sort -n | uniq | wc -l)
expect "收到序号去重后 50 个" "50" "$NALL"

# collector 退出码 0，统计行核对。
expect "collector 退出码 0" "0" "$COL_RC"
STATS=$(grep '^stats ' "$WORK/collector.out" | tr -d '\n')
expect "统计行" \
    "stats received=50 logged=50 sent=30 resent=20 dropped=0 errors=0 file_errors=0" \
    "$STATS"

# 日志文件里也应有 50 行。
NLOG=$(wc -l <"$WORK/statusd.log")
expect "日志文件 50 行" "50" "$NLOG"

# ---------- 用例 2：ulimit -f 2 模拟日志写不进 ----------
ULPORT=18799
(
    ulimit -f 2
    exec ./collector "$RX" --port "$ULPORT" --log "$WORK/ulim.log"
) >"$WORK/collector2.out" 2>&1 &
UL_PID=$!
sleep 0.3
../serial/serial_tx "$TX" --count 100 --split 6 --delay 2
sleep 1
if kill -0 "$UL_PID" 2>/dev/null; then
    : ; # 进程还活着，符合预期
else
    echo "FAIL: ulimit 用例里 collector 提前退出了"
    fail=1
fi
kill -TERM "$UL_PID"
wait "$UL_PID" 2>/dev/null
expect "文件受限时正常退出" 0 "$?"
UL_PID=

FE=$(sed -n 's/.*file_errors=\([0-9]*\).*/\1/p' "$WORK/collector2.out")
RECV2=$(sed -n 's/.*received=\([0-9]*\).*/\1/p' "$WORK/collector2.out")
if [ -n "$FE" ] && [ "$FE" -ge 1 ]; then
    : ;
else
    echo "FAIL: file_errors 没有增长"
    fail=1
fi
expect "ulimit 用例收到 100 帧" "100" "$RECV2"
expect "离线缓存上限" 36 "$(sed -n 's/.*dropped=\([0-9]*\).*/\1/p' "$WORK/collector2.out")"

if [ "$fail" -eq 0 ]; then
    echo "ok"
    exit 0
fi
exit 1
