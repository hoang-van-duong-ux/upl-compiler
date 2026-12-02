# Từ bài giảng đến trình biên dịch UPL chạy trên JVM

Dùng tài liệu này cùng [đặc tả triển khai BTL02](BTL02_DAC_TA_TRIEN_KHAI.md). Đặc tả quy định sản phẩm cần nộp và các quy ước của project. Tài liệu này giải thích vì sao mỗi pha cần dữ liệu từ pha trước, vị trí áp dụng trong mã C và cách xác định pha gây lỗi. Các ví dụ là kết quả kỳ vọng cho lần triển khai.

## Đọc tám bài giảng theo vấn đề cần giải quyết

| Bài giảng trong D:/Compiler/docs | Nội dung và liên hệ với project |
|---|---|
| **1-Introduction_to_Programming_Languages_EN.pptx** | Slide 9–18 phân biệt biên dịch, thông dịch và JIT. Slide 19–32 đi từ token đến phân tích ngữ nghĩa và sinh mã. UPL biên dịch trước thành lớp JVM. Khi viết báo cáo, tách ba công việc có thể kiểm chứng riêng là compiler C sinh Jasmin, assembler tạo class và JVM chạy main. |
| **2-Lexical_Analysis-EN.pptx** | Slide 4–22 nối khái niệm token với biểu thức chính quy. Slide 23–40 giải thích cách đi từ NFA sang DFA và bộ nhận dạng nhiều token. Trong BTL01, Flex thực hiện phần sinh bộ nhận dạng từ `upl.l`. Một ID hợp lệ về mặt từ vựng vẫn có thể chưa khai báo. Giữ vị trí token qua Bison tới AST để hai loại lỗi có thể chỉ đúng dòng. |
| **3-Syntax Analysis.pptx** | Slide 13–35 trình bày đệ quy trái, FIRST/FOLLOW, LL(1) và phục hồi lỗi. Slide 36–78 chuyển sang shift/reduce, bảng ACTION/GOTO, SLR, LR(1) và LALR. Slide 79–84 xử lý nhập nhằng, độ ưu tiên và phục hồi lỗi LR. Parser Bison hiện tại dùng các mức `expr/add_expr/mul_expr/factor`. Khi kiểm tra `1+2*3`, AST phải có gốc cộng và con phải là phép nhân. Luật `error ';'` cho phép tiếp tục chẩn đoán ở câu sau. |
| **4-Semantic Analysis.pptx** | Trọng tâm là dịch hướng cú pháp. Slide 3–13 phân biệt thuộc tính tổng hợp và kế thừa. Slide 14–23 giải thích thứ tự đánh giá theo phụ thuộc. Slide 24–27 dựng AST bằng Yacc. Áp dụng bằng cách truyền môi trường khai báo từ cha xuống và trả kiểu biểu thức từ con lên. Nhờ AST đã được dựng trong `upl.y`, có thể kiểm tra ngữ nghĩa bằng một lượt duyệt độc lập. |
| **Type Systems - Final.pptx** | Slide 2–18 dùng môi trường kiểu Γ và phán đoán Γ ⊢ e : T để giải thích tra tên và kiểm tra toán hạng. Slide 21–28 mở rộng sang gán, che tên, nhánh và vòng lặp. Slide 29–37 có hàm, return và mảng. Bài giảng minh họa một UPL rộng hơn grammar của project, có cả float và chuyển kiểu số. Chỉ hiện thực int, bool và các toán tử đã có trong `upl.y`. |
| **5-Intermediate Code Generation.pptx** | Slide 3–19 so sánh cây, DAG, TAC, quadruple và triple. Quadruple đặt tên kết quả tường minh, nên một kết quả so sánh có thể vừa được lưu vừa làm điều kiện. Slide 20–28 hạ cấu trúc điều khiển thành nhãn và bước nhảy. Slide 29–45 nối bảng ký hiệu, phạm vi và kiểm tra kiểu với dịch mã. Giữ mã khai báo và kiểu trong toán hạng TAC đến tận backend. |
| **Chapter8_Code_Generation_Final.pptx** | Slide 2–15 bàn về chọn lệnh theo máy đích. Slide 20–34 xác định basic block, cạnh điều khiển, liveness và lần dùng kế tiếp. Slide 38–78 bàn về thanh ghi, DAG và tối ưu cục bộ. Slide 79–96 nối tên với vị trí lúc chạy và chọn lệnh. Đích JVM dùng operand stack. Áp dụng phân tích basic block để kiểm tra bước nhảy, dùng slot cho biến và tạm. Cấp phát thanh ghi vật lý thuộc ví dụ máy đích trong bài giảng. |
| **Runtime Environments.pptx** | Slide 4–16 phân biệt bố trí bộ nhớ và bản ghi hoạt động. Slide 18–35 mô tả gọi/trở về, dữ liệu cục bộ và liên kết truy cập. Slide 38–48 trình bày heap và thu gom rác. Chương trình UPL hiện nằm trong một main. Hai khối lồng nhau có thể dùng hai slot khác nhau trong cùng một frame. JVM quản lý frame khi gọi phương thức println. Compiler C vẫn phải giải phóng AST, ký hiệu và TAC của chính nó. |

## Lộ trình triển khai trên mã hiện có

### 1. Cố định giao diện giữa parser và semantic checker

Điểm nối là nhánh thành công sau `yyparse()` trong `main` của `upl.y`, trước `free_ast(g_root)`. Duyệt các câu cùng khối bằng `next`. Tra bố cục từng nút trong `ast.h`, đặc biệt `N_DOWHILE` đặt thân trước điều kiện, còn `N_FOR` lưu init, cond, update, body theo thứ tự. Thứ tự lưu con của for khác thứ tự thực thi thân và cập nhật.

**Nghiệm thu.** Chế độ in AST vẫn xử lý được ví dụ BTL01. Khi có lỗi từ vựng/cú pháp, driver dừng trước khi gọi bộ kiểm tra kiểu. Chẳng hạn `int 2abc=1;` phải bị lexer phát hiện, còn `int x=true;` phải đi qua parser để semantic checker báo lỗi.

### 2. Gắn tên và kiểu lên AST

Mở phạm vi khi vào chương trình, khối hoặc vòng for. Khi gặp tên, tra từ phạm vi hiện tại ngược ra cha. Lưu mã ký hiệu ở cả lần đọc lẫn đích gán. Giữ các bản ghi còn sống sau khi đóng phạm vi để TAC vẫn truy cập được. Theo quy ước đặc tả, xét biểu thức khởi tạo trước khi đưa tên mới vào phạm vi. Với `N_BINOP`, kiểm tra hai con trước khi xác định kiểu kết quả. Mỗi nhánh của if đều phải được kiểm tra dù điều kiện là hằng.

**Nghiệm thu.** Trong `int x=1; if (true) then { bool x=false; print(x); } print(x);`, hai lần print phải liên kết lần lượt với x kiểu bool và x kiểu int. Với `if (false) then { print(z); }`, vẫn báo z chưa khai báo. Ghi dòng nguồn và nguyên nhân. Tiếp tục kiểm tra câu độc lập sau lỗi và dừng trước sinh TAC nếu còn lỗi.

### 3. Hạ AST có kiểu xuống TAC

Hàm dịch biểu thức trả một toán hạng có kiểu. Hàm dịch câu lệnh nối các quadruple vào danh sách theo thứ tự chạy. Sinh tạm mới cho mỗi phép hai ngôi. Với if/else, nhảy qua else khi kết thúc then. Với do, đặt nhãn đầu trước thân. Với for, sinh init một lần, rồi kiểm tra, thân, update và cạnh quay về kiểm tra. Bỏ điều kiện for tương ứng với vòng lặp luôn đúng. Ghi TAC ra tệp từ chính danh sách chuyển cho backend.

**Nghiệm thu.** Mỗi đích nhảy có đúng một nhãn định nghĩa, tên bị che khuất có mã biến riêng, biến tạm được định nghĩa trước khi dùng trên mọi đường đi tới chỗ dùng. Kiểm tra vòng for bằng đầu vào hữu hạn trước khi chạy ví dụ có thể lặp rất lâu.

### 4. Dịch TAC sang Jasmin và kiểm tra frame

Cấp slot 0 cho args, sau đó cấp slot riêng cho biến và tạm. Dịch phép cộng thành hai lần nạp, một iadd và một lần lưu. Khi dịch so sánh thành giá trị bool, hai nhánh lần lượt đẩy 0 và 1 rồi hợp tại cùng độ sâu stack. Giữ kiểu nguồn dù int và bool cùng dùng iload/istore, vì println cần descriptor tương ứng. Tính giới hạn locals từ slot lớn nhất và giới hạn stack từ độ sâu cực đại trên mọi đường điều khiển.

**Nghiệm thu.** Lắp ráp tệp .j rồi chạy `java -Xverify:all -cp out UplMain`. Nếu JVM báo lỗi tại nhãn hợp, đối chiếu trạng thái stack của mọi cạnh đi vào nhãn. Nếu lớp chạy nhưng in 0/1 thay cho false/true, kiểm tra kiểu của toán hạng print và descriptor của println.

## Một ví dụ đi qua cả bốn pha

```text
begin
    int x=2;
    bool ok=x*3>=6;
    print(ok);
end
```

Parser dựng biểu thức có gốc `>=` và con trái là phép nhân. Môi trường tại khai báo ok chứa x kiểu int. Hai toán hạng của phép nhân là int nên kết quả là int. So sánh kết quả đó với 6 cho bool, phù hợp với khai báo ok.

| TAC kỳ vọng | Dấu hiệu cần thấy trong Jasmin |
|---|---|
| `v0 = 2` | Nạp 2 rồi ghi slot của x. |
| `t0 = v0 * 3` | Nạp x, nạp 3, imul, lưu tạm int. |
| `t1 = t0 >= 6` | Nạp hai int, if_icmpge, tạo 0 hoặc 1 rồi lưu tạm bool. Trường hợp bằng nhau kiểm tra được sự khác biệt giữa > và >=. |
| `v1 = t1` | Ghi giá trị bool vào slot của ok. |
| `print v1` | Nạp System.out và ok, gọi println(Z)V. Stdout kỳ vọng là một dòng true. |

Với cách cấp một slot cho mỗi biến và tạm, ví dụ dùng 5 locals kể cả args. Với mẫu sinh mã trong bảng, độ sâu stack tối đa là 2. Hai con số này là mốc cho ví dụ, cần tính lại theo mã thực tế của từng chương trình.

## Thứ tự kiểm chứng và bằng chứng cho báo cáo

1. **Front end.** Chạy lại ví dụ cũ. Ghi token hoặc AST ở ca cần phân biệt lỗi nhận dạng, ưu tiên toán tử và lỗi kiểu.
2. **Ngữ nghĩa.** Lưu chẩn đoán cho ca trùng tên, tên ngoài phạm vi, điều kiện sai kiểu và nhiều lỗi độc lập. Dùng ca che tên để chứng minh thứ tự tra cứu.
3. **TAC.** Với một if/else và một vòng lặp, đánh dấu các basic block bắt đầu ở lệnh đầu, đích nhảy và lệnh ngay sau bước nhảy. Đối chiếu cạnh rơi xuống và cạnh nhảy với trình tự của chương trình UPL.
4. **JVM.** Giữ cùng đầu vào, TAC, Jasmin, class, lệnh chạy, mã thoát và stdout thực tế. So sánh stdout với kỳ vọng trong đặc tả. Một lần assembler thành công mới kiểm chứng được cú pháp Jasmin, còn chạy lớp mới kiểm tra được đầu ra.
5. **Điểm cộng tùy chọn.** Sau khi có baseline, thử gấp hằng trên AST với `print(1+2*3);`. Đối chiếu AST/TAC trước và sau, cùng đầu ra 7 ở cả hai chế độ. Nếu mở rộng sang loại biểu thức chung, phải chứng minh toán hạng vẫn giữ giá trị trong khoảng tái sử dụng. Ví dụ hai lần tính x+1 nằm hai phía của phép gán x cần được phân biệt.

