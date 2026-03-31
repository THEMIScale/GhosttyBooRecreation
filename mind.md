### 1. 文本文件读取实现
文件： src/app/terminal-data.tsx

读取流程：

1. 文件收集 ：
   
   - collectAllFilesRecursively 函数递归遍历 ./terminals 目录
   - 收集所有以 .txt 结尾的文件路径
2. 文件读取 ：
   
   - loadAllTerminalFiles 函数对每个文件执行以下操作：
     - 使用 fs.readFile(path, "utf8") 读取整个文件内容
     - 将内容按换行符分割成字符串数组： content.split(/\n/g)
     - 移除最后一个空行（如果存在）： content = content.slice(0, -1)
     - 将处理后的字符串数组存储在映射对象中