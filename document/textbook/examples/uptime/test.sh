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

check "固定输入 3661"        0 "1 时 1 分 1 秒"      ""                        ./uptime 3661
check "固定输入 0"           0 "0 时 0 分 0 秒"      ""                        ./uptime 0
check "固定输入 86399"       0 "23 时 59 分 59 秒"   ""                        ./uptime 86399
check "固定输入 93784 跨天"  0 "1 天 2 时 3 分 4 秒" ""                        ./uptime 93784
check "固定输入 3661.9 截断" 0 "1 时 1 分 1 秒"      ""                        ./uptime 3661.9
check "参数不是数字"         1 ""                    "第一列不是数字：abc"    ./uptime abc
check "参数带多余字符"       1 ""                    "第一列后面有意外的字符：12x" ./uptime 12x
check "参数是负数"           1 ""                    "开机时长不能是负数：-5" ./uptime -5
check "文件打不开"           1 ""                    "打不开 $tmp/none：No such file or directory" \
                                                     env UPTIME_FILE="$tmp/none" ./uptime
check "文件为空"             1 ""                    "$tmp/empty 里没有内容" \
                                                     env UPTIME_FILE="$tmp/empty" ./uptime
check "文件首列不是数字"     1 "读到：abc 100.00"    "第一列不是数字：abc 100.00" \
                                                     env UPTIME_FILE="$tmp/bad" ./uptime
check "文件首列带多余字符"   1 "读到：12x 100.00"    "第一列后面有意外的字符：12x 100.00" \
                                                     env UPTIME_FILE="$tmp/trailing" ./uptime
check "文件里的 3661.00"     0 "读到：3661.00 100.00
1 时 1 分 1 秒" "" env UPTIME_FILE="$tmp/good" ./uptime

echo
echo "本机 /proc/uptime 的实际读数（不计入通过与否）："
./uptime

exit $fail
