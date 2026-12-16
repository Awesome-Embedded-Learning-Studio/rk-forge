#!/bin/sh
# 固定输入测试。每个用例给定一个输入，分别比较退出码、标准输出和标准错误。
# 用法：make test，或者直接 ./test.sh
set -u
LC_ALL=C
export LC_ALL
cd "$(dirname "$0")"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
printf '3661.00 100.00\n' > "$tmp/good"
printf 'abc 100.00\n' > "$tmp/bad"
printf '12x 100.00\n' > "$tmp/trailing"
: > "$tmp/empty"

fail=0

# check 说明 期望退出码 期望标准输出 期望标准错误 命令...
check() {
    desc=$1
    want_rc=$2
    want_out=$3
    want_err=$4
    shift 4
    "$@" >"$tmp/out" 2>"$tmp/err"
    rc=$?
    got_out=$(cat "$tmp/out")
    got_err=$(cat "$tmp/err")
    if [ "$rc" = "$want_rc" ] && [ "$got_out" = "$want_out" ] && [ "$got_err" = "$want_err" ]; then
        echo "ok    $desc"
    else
        echo "FAIL  $desc"
        echo "      期望：退出码 $want_rc，输出[$want_out]，错误[$want_err]"
        echo "      实际：退出码 $rc，输出[$got_out]，错误[$got_err]"
        fail=1
    fi
}

check "固定输入 3661"        0 "1 时 1 分 1 秒"      ""                        ./uptool 3661
check "固定输入 0"           0 "0 时 0 分 0 秒"      ""                        ./uptool 0
check "固定输入 93784 跨天"  0 "1 天 2 时 3 分 4 秒" ""                        ./uptool 93784
check "参数不是数字"         1 ""                    "第一列不是数字：abc"    ./uptool abc
check "不认识的选项"         1 ""                    "不认识的选项：--bogus
用法：uptool [SECONDS | --file PATH | --raw [--file PATH]]" ./uptool --bogus
check "--file 缺路径"        1 ""                    "--file 后面要跟一个路径
用法：uptool [SECONDS | --file PATH | --raw [--file PATH]]" ./uptool --file
check "文件打不开"           1 ""                    "打不开 $tmp/none：No such file or directory" \
                                                     ./uptool --file "$tmp/none"
check "文件为空"             1 ""                    "$tmp/empty 里没有内容"   ./uptool --file "$tmp/empty"
check "文件首列不是数字"     1 "读到：abc 100.00"    "第一列不是数字：abc 100.00" \
                                                     ./uptool --file "$tmp/bad"
check "文件首列带多余字符"   1 "读到：12x 100.00"    "第一列后面有意外的字符：12x 100.00" \
                                                     ./uptool --file "$tmp/trailing"
check "--file 正常样本"      0 "读到：3661.00 100.00
1 时 1 分 1 秒" "" ./uptool --file "$tmp/good"
check "默认文件走 UPTIME_FILE" 0 "读到：3661.00 100.00
1 时 1 分 1 秒" "" env UPTIME_FILE="$tmp/good" ./uptool
check "--raw 正常样本"       0 "读到：3661.00 100.00
1 时 1 分 1 秒" "" ./uptool --raw --file "$tmp/good"
check "--raw 默认文件走 UPTIME_FILE" 0 "读到：3661.00 100.00
1 时 1 分 1 秒" "" env UPTIME_FILE="$tmp/good" ./uptool --raw
check "--raw 文件为空"       1 ""                    "$tmp/empty 里没有内容"   ./uptool --raw --file "$tmp/empty"

# --raw 配 fifo：写入端分两次写，中间隔一秒，检查 read 循环能把两段拼成一行。
mkfifo "$tmp/pipe"
( exec 3> "$tmp/pipe"; printf '36' >&3; sleep 1; printf '61.00 1.00\n' >&3 ) &
writer=$!
check "--raw fifo 分两次写入" 0 "读到：3661.00 1.00
1 时 1 分 1 秒" "" ./uptool --raw --file "$tmp/pipe"
wait "$writer"

# 本机真实文件只打印读数，不计入通过与否。
echo
echo "本机 /proc/uptime 的实际读数（不计入通过与否）："
./uptool

exit $fail
