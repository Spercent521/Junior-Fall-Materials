#!/bin/bash
# Normalize chapter filenames in the working directory or a supplied directory.
set -euo pipefail
script_path="$(cd -- "$(dirname -- "$0")" && pwd)/$(basename -- "$0")"

usage() {
  printf '用法: bash "%s" [目标目录] [-apply]\n' "$0"
  printf '不指定目录时处理运行命令时所在的文件夹（不是脚本所在目录）。\n'
  printf '默认只预览；加 -apply 才改名。不限文件类型，不递归子目录。\n'
  printf '支持: 第四章、第4章、Chap4、chap04-、4 标题、04-标题。\n'
  printf '输出: chap04-标题.原扩展名；发现重名时整批取消。\n'
}

apply=0
directory=""
for arg in "$@"; do
  case "$arg" in
    -apply) apply=1 ;;
    -h|--help) usage; exit 0 ;;
    -*) printf '错误：未知选项 %s\n' "$arg" >&2; usage >&2; exit 1 ;;
    *)
      if [[ -n "$directory" ]]; then
        printf '错误：只能指定一个目标目录。\n' >&2
        exit 1
      fi
      directory="$arg"
      ;;
  esac
done
if [[ -z "$directory" ]]; then
  directory="."
fi
if [[ ! -d "$directory" ]]; then
  printf '错误：目录不存在：%s\n' "$directory" >&2
  exit 1
fi
cd -- "$directory"
directory="$PWD"
printf '目标目录：%s\n范围：仅当前目录的普通文件，不递归，不处理符号链接。\n' "$directory"
if [[ "$apply" -eq 1 ]]; then
  printf '模式：执行（先检查完整批次）。\n'
else
  printf '模式：预览，不会修改文件。\n'
  printf '用法提示：确认预览无误后，加 -apply 才会执行改名：\n  bash %q %q -apply\n' "$script_path" "$directory"
fi

digit() {
  case "$1" in
    一) printf 1 ;; 二) printf 2 ;; 三) printf 3 ;;
    四) printf 4 ;; 五) printf 5 ;; 六) printf 6 ;;
    七) printf 7 ;; 八) printf 8 ;; 九) printf 9 ;;
    *) printf 0 ;;
  esac
}

chapter_number() {
  local value="$1" tens ones
  if [[ "$value" =~ ^[0-9]+$ ]]; then
    while [[ "${#value}" -gt 1 && "$value" == 0* ]]; do
      value="${value#0}"
    done
    [[ "${#value}" -le 4 ]] || return 1
    printf '%d' "$((10#$value))"
  elif [[ "$value" =~ ^([二三四五六七八九]?)十([一二三四五六七八九]?)$ ]]; then
    tens="${BASH_REMATCH[1]:-一}"
    ones="${BASH_REMATCH[2]}"
    printf '%d' "$(( $(digit "$tens") * 10 + $(digit "$ones") ))"
  elif [[ "$value" =~ ^[一二三四五六七八九]$ ]]; then
    digit "$value"
  else
    return 1
  fi
}

sources=()
targets=()
unchanged=0
ignored=0
conflict=0
while IFS= read -r -d '' path; do
  base="${path#./}"
  stem="$base"
  extension=""
  if [[ "$base" == *.* && "$base" != .* ]]; then
    stem="${base%.*}"
    extension=".${base##*.}"
  fi

  if [[ "$stem" =~ ^[[:space:]]*第[[:space:]]*([0-9一二三四五六七八九十]+)[[:space:]]*章(.*)$ ]]; then
    chapter="${BASH_REMATCH[1]}"
    title="${BASH_REMATCH[2]}"
  elif [[ "$stem" =~ ^[[:space:]]*[cC][hH][aA][pP][[:space:]]*([0-9]+)(.*)$ ]]; then
    chapter="${BASH_REMATCH[1]}"
    title="${BASH_REMATCH[2]}"
  elif [[ "$stem" =~ ^[[:space:]]*([0-9]+)[[:space:].、．:：_-]+(.*)$ ]]; then
    chapter="${BASH_REMATCH[1]}"
    title="${BASH_REMATCH[2]}"
  else
    ignored=$((ignored + 1))
    continue
  fi
  if ! number=$(chapter_number "$chapter") || [[ "$number" -eq 0 ]]; then
    printf '跳过：章号无法识别（支持 1-9999，中文一至九十九）：%s\n' "$base"
    ignored=$((ignored + 1))
    continue
  fi
  if [[ "$title" =~ ^[[:space:].、．:：_-]*(.*)$ ]]; then
    title="${BASH_REMATCH[1]}"
  fi
  while [[ "$title" == *[[:space:]] ]]; do
    title="${title%?}"
  done
  if [[ -z "$title" ]]; then
    printf '跳过：缺少标题：%s\n' "$base"
    ignored=$((ignored + 1))
    continue
  fi
  printf -v target 'chap%02d-%s%s' "$number" "$title" "$extension"
  if [[ "$base" == "$target" ]]; then
    unchanged=$((unchanged + 1))
    continue
  fi
  if [[ -e "./$target" || -L "./$target" ]]; then
    printf '冲突：%s -> %s（目标已存在）\n' "$base" "$target" >&2
    conflict=1
  fi
  for ((i=0; i<${#targets[@]}; i++)); do
    if [[ "${targets[i]}" == "$target" ]]; then
      printf '冲突：%s 与 %s 将变成同名文件 %s\n' "${sources[i]}" "$base" "$target" >&2
      conflict=1
    fi
  done
  sources[${#sources[@]}]="$base"
  targets[${#targets[@]}]="$target"
done < <(find . -maxdepth 1 -type f -print0)

if [[ "$conflict" -eq 1 ]]; then
  printf '整批取消：没有修改任何文件。请先解决上述冲突。\n' >&2
  exit 1
fi
count=${#sources[@]}
for ((i=0; i<count; i++)); do
  printf '  %s -> %s\n' "${sources[i]}" "${targets[i]}"
done
printf '汇总：待改名 %d 个，已规范 %d 个，跳过 %d 个。\n' "$count" "$unchanged" "$ignored"
if [[ "$apply" -eq 0 ]]; then
  if [[ "$count" -eq 0 ]]; then
    printf '没有需要改名的文件。\n'
  fi
  exit 0
fi
for ((i=0; i<count; i++)); do
  mv -n -- "./${sources[i]}" "./${targets[i]}"
  if [[ -e "./${sources[i]}" || -L "./${sources[i]}" ]]; then
    printf '执行中止：目标可能被其他程序创建；此前部分文件可能已改名。\n' >&2
    exit 1
  fi
done
printf '完成：已改名 %d 个文件。\n' "$count"
