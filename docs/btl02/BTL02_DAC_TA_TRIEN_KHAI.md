# Đặc tả triển khai BTL02 cho trình biên dịch UPL

Tài liệu bàn giao cho lần triển khai tiếp theo. Mục tiêu là biên dịch một tệp UPL hợp lệ thành lớp chạy được trên JVM, đồng thời giải thích được quá trình chuyển từ AST qua TAC đến bytecode. Căn cứ chấm điểm là mục 2 và 3 của `BTL02_EN-2026-1.docx`. Mục tiến độ ghi kết quả đã kiểm chứng. Các mục 5 và 6 mô tả kỳ vọng nghiệm thu.

## Nghiệm thu backend JVM ngày 04/12/2026

Đã hoàn thành phương án A. Compiler đọc UPL, kiểm tra ngữ nghĩa, sinh TAC có kiểu và dịch trực tiếp danh sách quadruple thành Jasmin qua `--jasmin`. Jasmin 3.0.3 lắp ráp lớp `UplMain`; JVM chạy phương thức main. Bộ mẫu gồm [UPL](../../samples/control/control.upl), [TAC](../../samples/control/control.tac), [Jasmin](../../samples/control/UplMain.j) và [class](../../samples/control/UplMain.class).

Slot 0 dành cho args, mã biến bắt đầu từ slot 1 và vùng tạm bắt đầu ngay sau slot biến lớn nhất. Mỗi mẫu lệnh TAC bắt đầu và kết thúc với stack rỗng. Mức đỉnh là 0 cho nhãn/goto, 1 cho copy/kiểm tra điều kiện và 2 cho toán tử hai ngôi hoặc print. Backend lấy đỉnh lớn nhất để ghi giới hạn stack. Tại điểm hợp sau phép so sánh, cả hai đường đều để lại đúng một giá trị 0/1. Kiểu của toán hạng quyết định gọi println(I)V hay println(Z)V.

### Tái hiện trên Windows bằng PowerShell

Từ thư mục gốc, cần Java trong PATH, MSYS2 với Bison, Flex và GCC nếu build lại. Dùng các lệnh dưới đây cho phiên bản hiện tại thay cho ví dụ giao diện đề xuất ở mục 6.

```powershell
$env:Path = 'C:\msys64\ucrt64\bin;C:\msys64\usr\bin;' + $env:Path
make

$jar = Join-Path $env:TEMP 'upl-jasmin-3.0.3-all.jar'
Invoke-WebRequest 'https://repo.maven.apache.org/maven2/ca/mcgill/sable/jasmin/3.0.3/jasmin-3.0.3-jar-with-dependencies.jar' -OutFile $jar
New-Item -ItemType Directory -Force out | Out-Null
.\build\bin\upl.exe --jasmin samples\control\control.upl | Set-Content -Encoding ascii out\UplMain.j
if ($LASTEXITCODE -ne 0) { throw 'UPL compilation failed' }
java -jar $jar -d out out\UplMain.j
java -Xverify:all -cp out UplMain
python tests/jvm/check.py $jar
```

**Kết quả thực tế.** JVM đã in bảy dòng cho mẫu control theo thứ tự `false, 0, 3, 2, 3, true, 5`. Bộ test đã lắp ráp và chạy bốn chương trình trong thư mục mới cho từng ca, bao gồm chương trình rỗng, giá trị mặc định, tràn số int, so sánh bool và biến/tạm có chỉ số slot vượt 255. Đầu vào sai ngữ nghĩa trả mã lỗi và không phát Jasmin. Hai bộ hồi quy TAC và ngữ nghĩa đều đạt.

## Tiến độ ngày 03/12/2026

| Hạng mục | Trạng thái và bằng chứng |
|---|---|
| Phân tích ngữ nghĩa (3,5 điểm theo đề) | **Đã triển khai** trong [semantic.c](../../src/frontend/semantic.c). Chế độ `--check` kiểm tra khai báo, phạm vi và kiểu. [Bộ test ngữ nghĩa](../../tests/semantic/check.py) đã chạy đạt, gồm ca hợp lệ, đối chiếu 18 chẩn đoán theo dòng và hồi quy sáu ví dụ BTL01. |
| Sinh mã ba địa chỉ (3 điểm theo đề) | **Đã triển khai** trong [tac.c](../../src/ir/tac.c) và [tac.h](../../src/ir/tac.h). Chế độ `--tac` xuất quadruple có kiểu thành văn bản. [Bộ test TAC](../../tests/tac/check.py) đã chạy đạt khi đối chiếu tệp mẫu, thực thi các nhánh và vòng lặp, kiểm tra các thành phần for rỗng và đầu vào sai. |
| Sinh bytecode JVM | **Bước tiếp theo** là dịch các quadruple sang Jasmin, lắp ráp tệp lớp rồi kiểm tra đầu ra trên JVM theo mục 4. |

**Kết quả thực tế.** Với [control.upl](../../samples/control/control.upl), compiler sinh mã khớp [control.tac](../../samples/control/control.tac). Khi thực thi TAC bằng trình kiểm thử, bảy dòng đầu ra lần lượt là `false`, `0`, `3`, `2`, `3`, `true`, `5`.

Để kiểm tra lại từ thư mục gốc của project trên Windows:

```powershell
.\build\bin\upl.exe --check tests\semantic\valid.upl
.\build\bin\upl.exe --tac samples\control\control.upl
python tests/semantic/check.py
python tests/tac/check.py
```

## 1. Điểm bắt đầu trong project

| Thành phần hiện có | Cách tiếp nối |
|---|---|
| `upl.l`, `upl.y` | Flex trả token và vị trí. Bison dựng AST, đếm lỗi và phục hồi ở dấu chấm phẩy. Hàm `main` nằm trong `src/main.c`. Sau `yyparse()`, hiện chương trình in AST rồi gọi `free_ast`. Gắn các pha mới trước khi giải phóng cây. |
| `ast.h`, `ast.c` | Dùng lại `Node`. Danh sách lệnh bắt đầu ở `kids[0]` của `N_PROGRAM/N_BLOCK`, nối bằng `next`. Mỗi nút có `line`. `N_DECL` giữ tên ở `text`, kiểu ở `text2`. Nút định danh và đích phép gán đều cần liên kết tới khai báo. |
| `Makefile`, `lextest.c` | Mở rộng target `upl` để liên kết các mô-đun mới, giữ công cụ kiểm tra lexer. Sửa nguồn `.l/.y` rồi tái sinh tệp Flex/Bison qua hệ thống build. Target `test` hiện duyệt ví dụ và in ra màn hình, cần thêm bước so sánh với kỳ vọng cho BTL02. |
| `examples/`, `CFG.pdf`, `Báo cáo BTL01.pdf` | Giữ bộ ví dụ và tài liệu BTL01 làm mốc đối chiếu. Dùng grammar đang build làm căn cứ viết chương trình UPL thử nghiệm. |

**Phương án thiết kế được chọn trong tài liệu.** Dùng phương án A của đề, sinh Jasmin từ TAC bằng C rồi dùng Jasmin Assembler tạo `.class`. Đề cho phép chọn một trong hai phương án. Jasmin giúp kiểm tra từng lệnh dịch qua tệp `.j` và phù hợp với project C hiện tại. Các quy ước về giá trị mặc định, thời điểm tên bắt đầu có hiệu lực và cách in bool dưới đây là quyết định thiết kế cho những điểm đề chưa ấn định.

## 2. Phân tích ngữ nghĩa · 3,5 điểm

Duyệt AST theo thứ tự xuất hiện của lệnh. Mỗi khai báo hợp lệ nhận một mã duy nhất, ví dụ `v0`. Bản ghi ký hiệu gồm mã, tên nguồn, kiểu, mã phạm vi và vị trí khai báo. Mỗi phạm vi biết phạm vi cha. Khi ra khỏi khối, đóng phạm vi tra cứu nhưng giữ bản ghi và liên kết từ AST cho đến khi sinh mã xong.

- Tạo phạm vi gốc cho chương trình và phạm vi con cho mỗi khối. Hai nhánh của `if` là hai phạm vi độc lập. Tra cứu từ trong ra ngoài. Cho phép che tên ở phạm vi con. Khai báo trùng trong cùng phạm vi là lỗi, giữ liên kết đến khai báo đầu tiên để phân tích tiếp.
- Với `for`, mở phạm vi trước phần khởi tạo và đóng sau cả vòng. Biến khai báo ở đầu vòng dùng được trong điều kiện, thân và cập nhật. Các tên khai báo trong thân chỉ có hiệu lực trong thân. Với `do ... while`, đóng khối thân trước khi phân tích điều kiện.
- Quy ước khai báo có hiệu lực sau biểu thức khởi tạo. Ví dụ, trong khối con, `int x = x + 1;` đọc biến `x` bên ngoài nếu có. Nếu chưa có khai báo khả kiến, báo lỗi ở lần đọc. Với khai báo thiếu giá trị đầu, quy ước gán `0` cho int và `false` cho bool mỗi khi thực thi khai báo.

| Cấu trúc | Kiểu hợp lệ và kết quả |
|---|---|
| Số, `true/false`, tên | Lần lượt có kiểu int, bool, kiểu của khai báo tìm thấy. Tên dùng để đọc hoặc gán phải được khai báo trước. |
| Khởi tạo và gán | Kiểu biểu thức phải trùng kiểu biến. |
| `+`, `*` | Hai int cho kết quả int. |
| `>`, `>=` | Hai int cho kết quả bool. |
| `==` | Hai toán hạng cùng kiểu int hoặc cùng kiểu bool cho kết quả bool. |
| Điều kiện `if`, `do ... while`, `for` | Phải là bool. Riêng điều kiện bị bỏ trống ở `for` được hiểu là luôn đúng. |
| `print(expr)` | Chấp nhận int hoặc bool. Mỗi lần in kết thúc một dòng. Quy ước hiển thị bool là `true` hoặc `false`. |

Ghi lỗi ngữ nghĩa ra stderr theo dạng `tệp:dòng: semantic error: nguyên nhân`. Dùng dòng đã lưu trên AST. Nêu tên biến hoặc toán tử, kiểu cần và kiểu nhận được khi thích hợp. Với lỗi trùng tên, kèm dòng khai báo đầu. Dùng kiểu lỗi nội bộ cho biểu thức sai để tránh báo dây chuyền, đồng thời vẫn duyệt toán hạng, nhánh và câu lệnh độc lập. Nếu lexer/parser có lỗi, dừng trước pha ngữ nghĩa. Nếu ngữ nghĩa có lỗi, trả mã thoát khác 0 và dừng trước pha sinh mã.

## 3. Sinh mã ba địa chỉ · 3 điểm

Dùng biểu diễn quadruple theo mục 6.2 của Dragon Book. Mỗi bản ghi có dạng `(op, arg1, arg2, result)`. Toán hạng phân biệt hằng, mã biến, biến tạm và nhãn. Giữ kiểu của hằng, biến và biến tạm để backend chọn lệnh in đúng. Mã biến lấy từ liên kết đã giải ở pha ngữ nghĩa. Cấp mã tạm và nhãn duy nhất trong mỗi chương trình.

| Quadruple (dấu gạch chỉ trường trống) | TAC văn bản |
|---|---|
| `(copy, x, –, d)` | `d = x` |
| `(op, x, y, t)`, với op thuộc `+ * > >= ==` | `t = x op y` |
| `(label, –, –, L)`, `(goto, –, –, L)` | `L:`, `goto L` |
| `(ifFalse, x, –, L)` | `ifFalse x goto L` |
| `(print, x, –, –)` | `print x` |

Sinh biểu thức từ các nút con trước, mỗi phép toán trả về một biến tạm có kiểu. Nút khai báo và gán phát lệnh copy tới đúng mã biến. Nút print sinh biểu thức rồi phát lệnh print. Xuất TAC văn bản từ chính danh sách quadruple mà backend sẽ đọc.

| Câu lệnh | Thứ tự sinh điều khiển |
|---|---|
| `if` | Tính điều kiện, nhảy tới cuối nếu sai, sinh nhánh then, đặt nhãn cuối. |
| `if/else` | Nhảy tới else nếu sai. Sau then nhảy qua else tới cuối. Đặt nhãn else, sinh nhánh else, đặt nhãn cuối. |
| `do ... while` | Đặt nhãn thân, sinh thân, tính điều kiện, nhảy tới cuối nếu sai, nhảy về thân nếu đúng. |
| `for` | Sinh init một lần, đặt nhãn kiểm tra, tính điều kiện và nhảy ra nếu sai, sinh thân, sinh update, nhảy về kiểm tra. Bỏ qua init/update rỗng. Khi thiếu điều kiện, bỏ bước kiểm tra. |

## 4. Sinh Java bytecode qua Jasmin · 3,5 điểm

Backend đọc TAC có kiểu và sinh lớp, ví dụ `UplMain`, với `.super java/lang/Object` và `.method public static main([Ljava/lang/String;)V`. Kết thúc main bằng `return` và `.end method`. Tên lớp phải khớp với tên gọi khi chạy JVM. Compiler chịu trách nhiệm dịch từng phép TAC. Jasmin chỉ lắp ráp tệp lớp. Đề cấm đường vòng sinh mã nguồn Java rồi gọi javac và cấm thư viện thay toàn bộ bước dịch TAC.

| TAC | Mẫu lệnh JVM/Jasmin |
|---|---|
| Hằng, biến và copy | Nạp hằng int bằng `ldc` hoặc lệnh hằng thích hợp. Bool dùng 0/1. Nạp biến hoặc tạm bằng `iload slot`. Ghi đích bằng `istore slot`. |
| `+`, `*` | Nạp trái rồi phải, phát `iadd` hoặc `imul`, lưu kết quả. |
| `>`, `>=`, `==` | Nạp hai toán hạng. Dùng `if_icmpgt`, `if_icmpge` hoặc `if_icmpeq` tới nhãn đúng. Nhánh sai đẩy 0 rồi nhảy tới điểm hợp. Nhánh đúng đẩy 1. Tại điểm hợp lưu kết quả bool. Dành vùng tên nhãn riêng cho backend. |
| Nhãn và bước nhảy | Phát nhãn hoặc `goto`. Với `ifFalse`, nạp điều kiện rồi dùng `ifeq`. Vòng lặp dùng cùng quy tắc nhãn và bước nhảy. |
| `print x` | Phát `getstatic java/lang/System/out Ljava/io/PrintStream;`, nạp x, gọi `invokevirtual java/io/PrintStream/println(I)V` cho int hoặc `println(Z)V` cho bool. |

Dành slot 0 cho `String[] args`. Cấp một slot riêng từ 1 trở đi cho mỗi mã biến và biến tạm. Hai biến che tên nhau phải có hai slot. Đặt `.limit locals` bằng chỉ số slot lớn nhất cộng một, ít nhất là 1. Việc khởi tạo mặc định ở mục 2 bảo đảm mọi đường thực thi đều ghi giá trị trước khi đọc biến.

Tính `.limit stack` từ độ sâu lớn nhất khi phát mã. Lệnh nạp tăng một, store giảm một, phép toán hai ngôi lấy hai và trả một, nhánh so sánh lấy hai, `ifeq` lấy một, lời gọi println lấy cả đối tượng và đối số. Theo dõi độ sâu trên từng nhánh. Hai đường tới nhãn hợp của phép so sánh đều phải mang đúng một int. Stack rỗng ở ranh giới giữa hai lệnh TAC và trước `return`. Kiểm tra lớp sinh ra bằng trình xác minh của JVM.

## 5. Ca nghiệm thu xuyên suốt

Dùng chương trình sau để bắt ba lỗi thường gặp cùng lúc: ghi nhầm biến bị che tên, đánh giá điều kiện do trước thân và gọi nhầm phiên bản println. Kết quả stdout kỳ vọng gồm bốn dòng theo thứ tự `3`, `1`, `true`, `false`.

```text
begin
    int x = 1;
    if (x == 1) then {
        int x = 3;
        print(x);
    } else { print(0); }
    print(x);
    bool run = true;
    do {
        print(run);
        run = false;
    } while (run);
    print(run);
end
```

**Kết quả ngày 05/12/2026.** Compiler đã dựng AST và kiểm tra ngữ nghĩa thành công. Trong [TAC sinh thực tế](../../samples/shadow_do/shadow_do.tac), `v1` là x bên ngoài, `v2` là x trong nhánh then và `v3` là run. Hai lệnh in x vì thế đọc hai biến khác nhau. Thân do in run rồi gán false trước khi kiểm tra điều kiện. Backend dùng `println(I)V` để in int và `println(Z)V` để in bool.

```text
v1 = 1
t0 = v1 == 1
ifFalse t0 goto L0
v2 = 3
print v2
goto L1
L0:
print 0
L1:
print v1
v3 = true
L2:
print v3
v3 = false
ifFalse v3 goto L3
goto L2
L3:
print v3
```

Jasmin 3.0.3 đã lắp ráp thành công. JVM chạy với `-Xverify:all`, trả mã 0 và in đúng bốn dòng. [Đầu vào](../../samples/shadow_do/shadow_do.upl) · [Jasmin](../../samples/shadow_do/UplMain.j) · [Class](../../samples/shadow_do/UplMain.class) · [Kỳ vọng](../../samples/shadow_do/expected.txt) · [Stdout thực tế](../../samples/shadow_do/actual.txt).

Từ thư mục gốc, chạy `java -Xverify:all -cp samples/shadow_do UplMain` để xem đầu ra của lớp mẫu. Chạy `make test-jvm` với `JASMIN_JAR` đã thiết lập để biên dịch lại từ UPL và đối chiếu stdout. Bộ test còn chạy một vòng do có điều kiện false ngay từ đầu để xác nhận thân vẫn thực thi một lần.

## 6. Bộ kiểm thử và cách thu bằng chứng

Trong bảng, các đoạn lệnh ngắn được đặt giữa `begin` và `end`. Với ca đúng, dịch vào thư mục đầu ra riêng, lắp ráp, chạy JVM và so sánh từng dòng stdout. Với ca sai, kiểm tra mã thoát, dòng lỗi, nguyên nhân và việc không sinh sản phẩm mới. Dùng thư mục đầu ra sạch cho mỗi ca để tránh lấy nhầm lớp của lần chạy trước.

| Ca | Đầu vào hoặc tình huống | Kỳ vọng |
|---|---|---|
| Hồi quy BTL01 | `examples/ex1_de_bai.upl` | Qua cú pháp. Pha ngữ nghĩa phát hiện nhiều lỗi, gồm so sánh int với bool, khai báo lại x và đọc b trước khai báo. |
| Hồi quy BTL01 | `examples/ex2_hop_le_for_long_nhau.upl` | Dùng để kiểm tra biên dịch và lắp ráp. Vòng đầu tăng i2 với điều kiện `i2 > 0`, có thể in rất nhiều dòng. Dùng ca hữu hạn bên dưới để đối chiếu stdout. |
| Lỗi đầu vào | Các tệp ex3 đến ex6 trong `examples/` | Lần lượt kiểm tra lỗi cú pháp, từ vựng, comment chưa đóng và thiếu end. Không chuyển sang sinh TAC. |
| Giá trị và kiểu | `int x; bool b; print(x); print(b); print(1+2*3); print(3>=3); print(true==false);` | Các dòng `0, false, 7, true, false`. |
| Rẽ nhánh | `if (false) then {print(1);} if (false) then {print(2);} else {print(3);}` | Một dòng `3`. |
| Vòng for hữu hạn | `for (int i=0; 3>i; i=i+1) {print(i);}` | Các dòng `0, 1, 2`. |
| Các phần for rỗng | `bool b=true; for (;b;) {print(1); b=false;}` và riêng `for (;;) {}` | Ca đầu in một dòng `1`. Ca sau chỉ đối chiếu TAC, lắp ráp và kiểm tra bước nhảy về đầu vòng. |
| Quay lại thân do | `int i=0; do { i=i+1; print(i); } while (2>i);` | Các dòng `1, 2`. |
| Phạm vi | `for (int i=0; false; ) {} print(i);` và riêng `do {bool b=false;} while(b);` | Mỗi ca báo tên ngoài phạm vi ở lần đọc. |
| Nhiều lỗi độc lập | Đặt `int a=true;`, `int a;`, `z=2;`, `if (1) then {}`, `print(false+1);` trên năm dòng liên tiếp | Báo sai kiểu khởi tạo, trùng khai báo, đích gán chưa khai báo, sai kiểu điều kiện và toán hạng. Vị trí phải khớp từng dòng. |
| Gán và so sánh | `bool b; b=2; print(1==false); print(b>0);` | Báo ba lỗi độc lập về kiểu. |

**Kết quả ngày 05/12/2026.** Đạt 16/16 ca trong [báo cáo thực tế](section6-results.json). Năm ca hữu hạn đã được lắp ráp và chạy với `java -Xverify:all`, hai ca chỉ biên dịch và lắp ráp (ex2 và vòng for vô hạn), chín ca có lỗi trả mã 1 ở cả hai chế độ xuất TAC và Jasmin. Compiler không xuất mã ở các ca lỗi. Riêng ex1 đã chạy thành công ở chế độ phân tích cú pháp trước khi kiểm tra các lỗi ngữ nghĩa.

**Tái hiện từ thư mục gốc** sau khi build compiler và chuẩn bị Jasmin 3.0.3 theo [README](../../README.md). Trên PowerShell, đặt `$env:JASMIN_JAR` trỏ đến JAR rồi chạy:

```powershell
python tests/acceptance/section6.py "$env:JASMIN_JAR" --report build/section6.json
```

[Bộ kiểm thử](../../tests/acceptance/section6.py) tạo thư mục tạm mới cho mỗi ca, lưu đầu vào, kỳ vọng, mã thoát, stdout và stderr của từng bước đã chạy vào JSON. Khóa `status` cho biết PASS/FAIL; ca trượt có thêm `reason`. Với ca hợp lệ, bộ test gọi lần lượt `--tac`, `--jasmin` và Jasmin Assembler, kiểm tra sự tồn tại của class rồi chạy JVM cho các ca có stdout kỳ vọng. Với ca sai, bộ test đối chiếu vị trí và nguyên nhân chẩn đoán, kiểm tra stdout rỗng và thư mục chỉ còn tệp nguồn. Lệnh kiểm thử trả mã khác 0 nếu có ca trượt.

## 7. Trình tự bàn giao và điều kiện hoàn tất

Bộ nộp ngày 05/12/2026 gồm ba phần bắt buộc: ngữ nghĩa, TAC và sinh bytecode qua Jasmin. Tối ưu hóa AST/TAC là phần tự chọn chưa triển khai.

| Bước nghiệm thu | Tài liệu và điều kiện đạt |
|---|---|
| 1. Dựng compiler | Giải nén bộ nộp, vào thư mục có Makefile. Theo [README](../../README.md), chạy `make -j` để tạo upl và lextest từ mã nguồn. |
| 2. Kiểm tra frontend và TAC | Chạy `make test`. Ca sai phải trả lỗi đúng vị trí; TAC của chương trình hợp lệ phải khớp mẫu và cho đầu ra kỳ vọng. |
| 3. Kiểm tra JVM | Thiết lập JASMIN_JAR rồi chạy `make test-jvm`. Sáu chương trình hợp lệ phải qua xác minh JVM và khớp stdout. Đầu vào sai phải dừng trước khi phát Jasmin. |
| 4. Đối chiếu kết quả | Chạy lại mục 6 vào báo cáo mới, đối chiếu cả 16 ca với [kết quả thực tế](section6-results.json). Chạy lớp từ mỗi thư mục [control](../../samples/control) và [shadow_do](../../samples/shadow_do), so stdout với expected.txt cùng thư mục. |
| 5. Đọc báo cáo và kiểm kê | [Báo cáo BTL02](BAO_CAO_BTL02.md) mô tả kiến trúc, bảng ký hiệu, luật kiểu, quadruple, dịch TAC sang JVM, cấp local slot và giới hạn stack. Mỗi bộ mẫu có UPL, TAC, Jasmin và class tương ứng. |
