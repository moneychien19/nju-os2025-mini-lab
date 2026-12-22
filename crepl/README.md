# M4 - crepl

[Requirements](https://jyywiki.cn/OS/2025/labs/M4.md)

## Run

```bash
make
./crepl
```

```
crepl> int gcd(int a, int b) { return b ? gcd(b, a % b) : a; }
OK.
crepl> gcd(256, 144) * gcd(56, 84)
= 448.
```

## Test

```bash
make
TK_RUN=1 ./crepl < /dev/null
```

TestKit 會在 `main` 結束之後才跑測試，所以要讓 stdin 直接 EOF（`< /dev/null`），或在互動介面按 Ctrl-D。

## What I've Learned

### 整體流程

讀一行 → 判斷是函數還是表達式 → 寫進 `/tmp` 的 `.c` → `fork` + `execvp` 呼叫 gcc 編成 `.so` → `dlopen` 載入自己的位址空間 →（表達式）`dlsym` 找到 wrapper 並呼叫。

### 為什麼要編成 `.so` 載入，而不是編成執行檔跑起來讀輸出？

- Lab 要求主進程自己計算出結果。編成執行檔的話，`gcd` 的機器碼會在另一個進程裡
- `dlopen` 會把 `.so` mmap 進 crepl 自己的位址空間，拿到的是函數指標，CPU 直接在 crepl 裡執行剛編譯出來的機器碼
- 載入後的函數會一直留在記憶體裡，後面的程式碼可以直接呼叫，不用重新編譯

### 為什麼表達式需要 wrapper function？每個 wrapper 為什麼要有不同的名字？

- C 檔案的最外層只能放宣告和定義，表達式不能單獨編譯
- 就算能編譯，`.so` 沒有 `main`，不會自己執行；結果也沒地方交回來
- 包成 `int __expr_wrapper_N() { return <expr>; }` 一次解決三件事：合法的 C、有名字可以 `dlsym`、用 `return` 把值交回來
- 名字要帶編號：用了 `RTLD_GLOBAL` 之後，同名符號會先找到最早載入的那個，`5 * 5` 可能安靜地印出上一個表達式的答案
- 計數器用 `static`，讓它的值在多次呼叫之間保留
- `dlsym` 回傳 `void *`，要轉成函數指標 `int (*func)(void)` 才能呼叫

### 新的程式碼要怎麼呼叫之前定義的函數？

有兩道關卡：

1. **編譯器**：gcc 一次只看一個檔案，不知道 `gcd` 長什麼樣子（`call to undeclared function`）
   - 每成功定義一個函數，就把第一個 `{` 之前的部分加上 `;` 存成宣告，之後每次編譯都放在原始碼最前面，作用跟 `.h` 一樣
   - 函數本身也需要這些宣告（例如 `sum_sq` 呼叫 `sq`），所以在共用的 `compile_and_load` 裡寫入
   - 只有編譯**成功**才加入宣告，否則一個壞掉的宣告會讓之後所有的編譯都失敗
2. **macOS 的 linker**：Apple ld 預設不允許 `.so` 裡有未定義的符號（`Undefined symbols: "_gcd"`）
   - 加上 `-undefined dynamic_lookup`，把未定義的符號留到載入時再找
   - Linux 的 GNU ld 預設就允許，而且不認得這個選項，所以用 `#ifdef __APPLE__` 只在 macOS 上加
