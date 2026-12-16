#!/bin/sh
# 串口收发测试。用 socat 建一对虚拟串口，发送端按不同方式发 20 帧，
# 比对接收端解出的帧序列、计数和退出码。
# 用法：make test，或者直接 ./test.sh
set -u
LC_ALL=C
export LC_ALL
cd "$(dirname "$0")"

tmp=$(mktemp -d "$PWD/.test-tmp.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
fail=0

# 生成期望输出。参数：最后一个 ok 帧的 seq 要跳过的 seq ok 数 err 数 partial
gen_expect() {
    i=1
    while [ "$i" -le "$1" ]; do
        if [ "$i" -ne "$2" ]; then
            printf 'frame seq=%d value=%d\n' "$i" "$((i * 10))"
        fi
        i=$((i + 1))
    done
    printf 'total=%d ok=%d err=%d partial=%d\n' "$(( $3 + $4 ))" "$3" "$4" "$5"
}

# 起 socat，从它的 stderr 解析出两个 pty 路径。
socat -d -d pty,raw,echo=0 pty,raw,echo=0 2>"$tmp/socat.log" &
SOCAT_PID=$!
sleep 1
RX_TTY=$(sed -n 's/.*\(\/dev\/pts\/[0-9]*\).*/\1/p' "$tmp/socat.log" | sed -n 1p)
TX_TTY=$(sed -n 's/.*\(\/dev\/pts\/[0-9]*\).*/\1/p' "$tmp/socat.log" | sed -n 2p)
if [ -z "${RX_TTY:-}" ] || [ -z "${TX_TTY:-}" ]; then
    echo "FAIL  没能从 socat 日志解析出两个 pty："
    cat "$tmp/socat.log"
    kill "$SOCAT_PID" 2>/dev/null
    exit 1
fi

# run_case 描述 期望输出文件 发送端命令...
run_case() {
    desc=$1
    want=$2
    shift 2
    ./serial_rx "$RX_TTY" --timeout 500 >"$tmp/rx.out" 2>"$tmp/rx.err" &
    rx_pid=$!
    sleep 0.3
    "$@" "$TX_TTY"
    wait "$rx_pid"
    rc=$?
    got=$(cat "$tmp/rx.out")
    if [ "$rc" -eq 0 ] && [ "$got" = "$want" ]; then
        echo "ok    $desc"
    else
        echo "FAIL  $desc"
        echo "      期望退出码 0，输出："
        echo "$want" | sed 's/^/        /'
        echo "      实际退出码 $rc，输出："
        echo "$got" | sed 's/^/        /'
        echo "      接收端 stderr：$(cat "$tmp/rx.err")"
        fail=1
    fi
}

gen_expect 20 0 20 0 0 > "$tmp/e1"
run_case "整帧发，split 6"   "$(cat "$tmp/e1")" ./serial_tx --count 20 --split 6
gen_expect 20 0 20 0 0 > "$tmp/e2"
run_case "一字节一发，split 1" "$(cat "$tmp/e2")" ./serial_tx --count 20 --split 1
gen_expect 20 0 20 0 0 > "$tmp/e3"
run_case "两字节一发，split 2" "$(cat "$tmp/e3")" ./serial_tx --count 20 --split 2
gen_expect 20 0 20 0 0 > "$tmp/e4"
run_case "三字节一发，split 3" "$(cat "$tmp/e4")" ./serial_tx --count 20 --split 3
gen_expect 20 3 19 1 0 > "$tmp/e5"
run_case "第 3 帧校验坏，corrupt 3" "$(cat "$tmp/e5")" \
    ./serial_tx --count 20 --split 6 --corrupt 3
gen_expect 10 0 10 0 1 > "$tmp/e6"
run_case "尾帧只发半帧，drop-half" "$(cat "$tmp/e6")" \
    ./serial_tx --count 11 --split 6 --drop-half

kill "$SOCAT_PID" 2>/dev/null

exit $fail
