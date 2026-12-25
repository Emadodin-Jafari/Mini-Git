# Mini-Git

پروژهٔ پایانی درس ساختمان داده

پیاده‌سازی ساده‌ای از Git با زبان C++17. برنامه نسخه‌های فایل‌ها را در پوشهٔ `.minigit` ذخیره می‌کند و دستورهای پایه را بدون استفاده از ساختمان داده یا الگوریتم مرتب‌سازی آماده انجام می‌دهد.

اعضای گروه: نام و شماره دانشجویی خود را اینجا بنویسید.

## قابلیت‌ها

- راه‌اندازی مخزن با `init`
- اضافه کردن فایل به صف Staging و نمایش آن با `add` و `status`
- ثبت کامیت و ذخیرهٔ محتوای فایل‌ها در `.minigit/objects`
- بازگرداندن فایل‌ها به وضعیت یک کامیت با `checkout`
- مدیریت شاخه‌ها با `branch`
- نمایش کامیت‌ها بر اساس زمان با `log --date-order`
- نمایش فایل‌های HEAD بر اساس حجم با `ls-files --sort=size`
- ذخیره و بازیابی موقت تغییرات با `stash` و `stash pop`
- برگرداندن آخرین عملیات با `undo`
- حذف کامیت‌های بدون ارجاع با `gc`

## ساختمان داده‌های استفاده‌شده

| ساختار | فایل | کاربرد |
|---|---|---|
| Queue (صف، FIFO) | `src/core/Queue.h` | نگهداری فایل‌های Stage شده در `g_staging` |
| Stack (پشته، LIFO) | `src/core/Stack.h` | نگهداری Stashها در `g_stash` و تاریخچهٔ Undo در `g_undo` |
| Iterator | `Queue.h` و `Stack.h` | پیمایش صف و پشته بدون دسترسی مستقیم به گره‌ها |
| لیست پیوندی یک‌طرفه | `src/core/CommitList.h`، `Branch.h`، `Commit.h` | نگهداری کامیت‌ها و شاخه‌ها |

`Queue` و `Stack` با لیست پیوندی پیاده شده‌اند. صف علاوه بر `enqueue` و `dequeue` متد `removeLast` هم دارد تا برای برگرداندن عمل `add` و `stash pop` استفاده شود. Iterator فقط خواندنی است و از `hasNext` و `next` استفاده می‌کند.

## الگوریتم‌ها

- **`branch`**: نام شاخه‌ها با Insertion Sort مرتب می‌شود.
- **`log --date-order`**: کامیت‌ها با Merge Sort بر اساس زمان (جدیدتر اول) مرتب می‌شوند. اگر زمان دو کامیت برابر باشد، شناسهٔ بزرگ‌تر اول می‌آید.
- **`ls-files --sort=size`**: فایل‌های کامیت HEAD اول با Merge Sort بر اساس نام مرتب می‌شوند، سپس با Radix Sort (پایه ۲۵۶ و ۸ مرحله) بر اساس حجم به صورت نزولی مرتب می‌شوند. به این ترتیب فایل‌های هم‌حجم ترتیب نام خود را حفظ می‌کنند.
- **`gc`**: با پیمایش والدهای هر شاخه و HEAD، کامیت‌های قابل دسترس مشخص می‌شوند و کامیت‌های بدون ارجاع حذف می‌شوند.
- **هش فایل**: برای نام‌گذاری objectها از تابع FNV-1a 64-bit استفاده می‌شود.

## ساختار پوشهٔ `.minigit`

```
.minigit/
  objects/        محتوای فایل‌ها با نام هش
  stash/
    <id>/
      manifest.txt
      file_0, file_1, ...
      prev_0, prev_1, ...
  staging.txt
  stash.txt
  undo.txt
  undo_commit_<id>.txt
  commits.txt
  branches.txt
  head.txt
```

قالب فایل‌ها:

- `staging.txt`: هر خط `name|size`
- `stash.txt`: هر خط `id|count|stagedCount`
- `undo.txt`: هر خط `type|name|id|count`
- `commits.txt`: خط `C|id|parentId|timestamp|message` و بعد از آن برای هر فایل خط `F|name|size|hash`
- `branches.txt`: هر خط `B|name|commitId`
- `head.txt`: یک خط `branch|commitId`
- `stash/<id>/manifest.txt`: هر خط `name|size|staged`
- `prev_<i>`: نسخهٔ قبلی فایل در محیط کاری، برای برگرداندن `stash pop` با `undo`
- `undo_commit_<id>.txt`: عکس صف Staging پیش از کامیت (با قالب `staging.txt`) برای `undo commit`. بعد از `undo commit` یا `checkout` پاک می‌شود.

## دستورها

| دستور | کار |
|---|---|
| `minigit init` | ساخت پوشهٔ `.minigit` و فایل‌های اولیه. شاخهٔ `master` ساخته می‌شود. |
| `minigit add <file>` | بررسی وجود فایل، ثبت اندازه و اضافه کردن آن به انتهای صف Staging |
| `minigit status` | نمایش فایل‌های صف Staging با Iterator |
| `minigit commit -m "message"` | ذخیرهٔ محتوای فایل‌های صف در `objects`، ساخت کامیت جدید با فایل‌های کامیت والد و فایل‌های صف، تخلیهٔ صف و جابه‌جایی HEAD |
| `minigit checkout <id>` | برگرداندن محتوای فایل‌های کامیت مورد نظر از `objects` (با ساخت پوشهٔ والد در صورت نیاز)، حذف فایل‌هایی که در آن کامیت نیستند و قرار دادن فایل‌ها در صف Staging. اگر تغییر محلی یا Stage شده‌ای از بین برود، با خطا متوقف می‌شود. |
| `minigit branch` | نمایش نام شاخه‌ها به ترتیب الفبایی. شاخهٔ جاری با `*` مشخص می‌شود. در حالت HEAD جداشده هیچ شاخه‌ای با `*` مشخص نمی‌شود و خط `HEAD detached at commit N` چاپ می‌شود. |
| `minigit branch <name>` | ساخت شاخهٔ جدید در کامیت HEAD |
| `minigit log --date-order` | نمایش کامیت‌ها از جدید به قدیم همراه با تاریخ، والد، پیام و فایل‌ها |
| `minigit ls-files --sort=size` | نمایش فایل‌های کامیت HEAD از بزرگ به کوچک |
| `minigit stash` | ذخیرهٔ فایل‌های صف و فایل‌های تغییرکردهٔ HEAD در پشتهٔ Stash، تخلیهٔ صف و برگرداندن فایل‌های تغییرکرده به وضعیت HEAD |
| `minigit stash pop` | برداشتن آخرین Stash از پشته، برگرداندن فایل‌ها به محیط کاری و صف. اگر تغییر جدید کاربر با Stash تداخل داشته باشد، با خطا متوقف می‌شود. |
| `minigit undo` | برگرداندن آخرین عمل `add`، `stash`، `stash pop`، `commit` یا `branch` |
| `minigit gc` | حذف کامیت‌هایی که از هیچ شاخه‌ای یا از HEAD قابل دسترس نیستند |

نکته‌ها:

- `stash` اگر صف خالی باشد ولی فایلِ ردیابی‌شده‌ای با HEAD فرق داشته باشد، آن فایل را ذخیره می‌کند.
- بعد از ذخیره در `stash`، فایل‌های ردیابی‌شده در HEAD به نسخهٔ HEAD برمی‌گردند و فایل‌های جدیدِ Stage شده که در HEAD نیستند از محیط کاری حذف می‌شوند. محتوای آن‌ها در Stash نگهداری می‌شود.
- فایل‌هایی که هنگام `stash` در صف بودند، در `stash pop` به صف برمی‌گردند. فایل‌های تغییرکرده‌ای که Stage نشده بودند فقط در محیط کاری برمی‌گردند.
- در `stash pop` فایل‌های Stash به انتهای صف فعلی اضافه می‌شوند تا فایل‌های تازه Stage شده از بین نروند. اگر فایلی از قبل در صف باشد، دوباره به صف اضافه نمی‌شود.
- `stash pop` فایلی را بازنویسی می‌کند که یا با نسخهٔ Stash یکی باشد یا هنوز در وضعیت تمیز HEAD باشد. اگر فایل بعد از `stash` تغییر جدیدی داشته باشد و با هیچ‌کدام یکی نباشد، `stash pop` با خطا متوقف می‌شود و چیزی تغییر نمی‌کند.
- هر کامیت تصویر کامل فایل‌های پروژه است: فایل‌های کامیت والد به ارث می‌رسند و فایل‌های صف روی آن‌ها به‌روز یا اضافه می‌شوند.
- `undo` برای `stash` صف Staging و پشتهٔ Stash را به حالت قبل برمی‌گرداند. اگر فایل هنوز در وضعیت تمیز HEAD باشد، محتوای Stash را به آن برمی‌گرداند؛ ویرایش‌های بعد از `stash` حفظ می‌شوند.
- `undo` برای `stash pop` فقط وقتی کار می‌کند که فایل بعد از `stash pop` تغییر نکرده باشد. در این حالت نسخهٔ قبلی فایل‌ها (`prev_`) را برمی‌گرداند و اعضای اضافه‌شده به صف را حذف می‌کند.
- `undo` برای `commit` صف Staging را دقیقاً به همان حالت قبل از کامیت برمی‌گرداند، حتی اگر محتوای فایل با کامیت والد یکی باشد.
- `checkout` تاریخچهٔ Undo را پاک می‌کند، چون صف Staging تغییر می‌کند. `checkout` شاخهٔ جاری را جابه‌جا نمی‌کند و فقط HEAD را روی کامیت انتخاب‌شده قرار می‌دهد. به همین دلیل `gc` کامیت‌های جدیدتر شاخه را حذف نمی‌کند.
- `checkout` پیش از تغییر فایل‌ها، تغییرات محلی و Stage شده و فایل‌های بدون کامیت را بررسی می‌کند. اگر قرار باشد تغییری از بین برود، متوقف می‌شود و پیام خطا می‌دهد.
- در حالت HEAD جداشده، پیام `checkout` عبارت `(detached HEAD)` را نشان می‌دهد و در خروجی `branch` هیچ شاخه‌ای با `*` مشخص نمی‌شود.
- `commit` وقتی HEAD روی نوک شاخهٔ جاری باشد، HEAD و آن شاخه را با هم جلو می‌برد. اگر HEAD روی کامیت قدیمی باشد، فقط HEAD جلو می‌رود و شاخه سر جای خود می‌ماند.
- در نام فایل‌ها نمی‌توان از `|` یا خط جدید استفاده کرد. پیام کامیت نباید خالی یا چندخطی باشد.
- اگر ذخیرهٔ اطلاعات در `.minigit` شکست بخورد، برنامه پیام `Error: could not save Mini-Git data.` را چاپ می‌کند و با کد ۱ خارج می‌شود.

## کامپایل و اجرا

### با CMake

```bash
cd Mini-Git
cmake -S . -B build
cmake --build build
```

فایل اجرایی با نام `Mini_Git` در پوشهٔ `build` ساخته می‌شود. در CLion هم می‌توانید پروژه را باز کنید و CMake را Reload کنید.

### با g++

```bash
cd Mini-Git
g++ -std=c++17 -Wall -Wextra -o minigit main.cpp src/commands/*.cpp src/storage/*.cpp
```

### اجرا

برنامه را در پوشهٔ پروژه‌ای که می‌خواهید مخزن Mini-Git باشد اجرا کنید:

```bash
./minigit init
```

در ویندوز به جای `./minigit` از `minigit.exe` استفاده کنید.

## نمونهٔ خروجی

```text
$ minigit init
Initialized empty Mini-Git repository in .minigit

$ echo Hello > a.txt
$ echo 1234567890 > big.txt
$ minigit add a.txt
Staged: a.txt (6 bytes)
$ minigit add big.txt
Staged: big.txt (11 bytes)
$ minigit status
Staging area:
  a.txt (6 bytes)
  big.txt (11 bytes)

$ minigit commit -m "first"
Committed 2 file(s) with id 1: first

$ echo World > a.txt
$ minigit stash
Stashed 1 file(s) with id 1.
$ minigit undo
Undid stash 1

$ minigit add a.txt
Staged: a.txt (6 bytes)
$ minigit stash
Stashed 1 file(s) with id 2.
$ minigit stash pop
Restored stash 2 to the working folder and staging area.
$ minigit commit -m "second"
Committed 2 file(s) with id 2: second

$ echo Extra > extra.txt
$ minigit add extra.txt
Staged: extra.txt (6 bytes)
$ minigit commit -m "third"
Committed 3 file(s) with id 3: third

$ minigit log --date-order
commit 3
Date: 2026-12-25 18:31:22
Parent: 2
Message: third
Files (3):
  a.txt (6 bytes)
  big.txt (11 bytes)
  extra.txt (6 bytes)

commit 2
Date: 2026-12-25 18:31:22
Parent: 1
Message: second
Files (2):
  a.txt (6 bytes)
  big.txt (11 bytes)

commit 1
Date: 2026-12-25 18:31:21
Parent: 0
Message: first
Files (2):
  a.txt (6 bytes)
  big.txt (11 bytes)

$ minigit checkout 1
HEAD is now at commit 1 (detached HEAD): first
$ cat a.txt
Hello
$ minigit ls-files --sort=size
11 big.txt
6 a.txt

$ minigit branch dev
Created branch dev at commit 1
$ minigit branch
  dev
  master
HEAD detached at commit 1
```
