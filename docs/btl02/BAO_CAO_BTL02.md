# Báo cáo BTL02 — Trình biên dịch UPL

Compiler chuyển chương trình UPL có hai kiểu int và bool thành lớp UplMain chạy trên JVM. Bộ nộp dùng phương án A của đề: backend C dịch từng lệnh TAC thành Jasmin, sau đó Jasmin 3.0.3 lắp ráp tệp lớp. Hướng dẫn cài đặt và chạy nằm trong [README](../../README.md).

## Kiến trúc và ranh giới giữa các pha

| Pha | Đầu vào → đầu ra | Điểm kiểm tra |
|---|---|---|
| Flex và Bison | Tệp UPL → token có vị trí → AST | Parser dựng nút khai báo, biểu thức và điều khiển, giữ số dòng. CLI mặc định in cây. |
| Phân tích ngữ nghĩa | AST → AST có kiểu và liên kết khai báo | `--check` trả mã 1 khi phát hiện lỗi. Các pha sau chỉ nhận chương trình đã qua kiểm tra. |
| Sinh TAC | AST đã kiểm tra → danh sách quadruple | `--tac` xuất chính danh sách lệnh trung gian dùng cho backend. |
| Sinh mã đích | TAC có kiểu → Jasmin → class | `--jasmin` xuất main tĩnh. Assembler và JVM được gọi riêng để xác định pha gây lỗi. |

Driver điều phối và giải phóng AST/TAC trong [main.c](../../src/main.c). Các pha nằm trong [frontend](../../src/frontend), [ir](../../src/ir) và [backend](../../src/backend).

## Bảng ký hiệu và kiểm tra kiểu

Mỗi nút khai báo là một bản ghi ký hiệu gồm tên, kiểu, dòng khai báo, mã phạm vi và mã biến duy nhất. Checker giữ đầu danh sách các khai báo đang thấy. Khi vào khối, checker lưu đầu danh sách cũ; khi thoát khối, nó phục hồi đầu danh sách đó. Tra cứu từ đầu danh sách chọn được khai báo gần nhất. Một nút đọc hoặc gán lưu con trỏ đến đúng khai báo trên AST, nên liên kết vẫn tồn tại sau khi đóng phạm vi. Khai báo trong phần đầu của for có hiệu lực tới hết vòng. Thân do có phạm vi riêng, kết thúc trước điều kiện while.

Biểu thức khởi tạo được xét trước khi đưa tên mới vào bảng. Khai báo thiếu giá trị đầu nhận 0 hoặc false khi thực thi. Checker phát hiện tên chưa khai báo và tên trùng trong cùng phạm vi. Khởi tạo và gán đòi hai kiểu trùng nhau. Phép + và * nhận hai int, trả int. Phép > và >= nhận hai int, trả bool. Phép == nhận hai toán hạng cùng kiểu và trả bool. Điều kiện phải là bool; print nhận cả hai kiểu. Kiểu lỗi nội bộ giúp bỏ chẩn đoán kéo theo từ toán hạng đã sai và tiếp tục xét câu độc lập.

## Biểu diễn TAC và hạ cấu trúc điều khiển

Mỗi quadruple chứa op, arg1, arg2, result. Toán hạng phân biệt hằng, biến, tạm, nhãn và trường trống. Biến dùng mã khai báo, tạm dùng bộ đếm riêng; cả hai giữ kiểu. Duyệt hai con của phép toán trước rồi phát lệnh ghi tạm. Với if/else, nhánh sai đi tới else và cuối then nhảy qua else. Với do, sinh thân trước điều kiện. Với for, thực hiện init một lần rồi lặp qua kiểm tra, thân và update. Điều kiện rỗng tạo cạnh quay lại vô điều kiện.

## Chọn lệnh JVM và quản lý frame

| TAC | Mã đích chính | Đỉnh stack của mẫu |
|---|---|---:|
| Copy | ldc hoặc iload, sau đó istore | 1 |
| Cộng, nhân | Nạp hai int, iadd hoặc imul, istore | 2 |
| So sánh | if_icmpgt/ge/eq, hai nhánh đẩy 0 hoặc 1 rồi hợp và istore | 2 |
| ifFalse | Nạp điều kiện, ifne bỏ qua goto_w khi đúng | 1 |
| Nhãn, goto | Nhãn Jasmin, goto_w | 0 |
| Print | getstatic System.out, nạp đối số, gọi println(I)V hoặc println(Z)V | 2 |

Slot 0 chứa args. Biến vN dùng slot N. Với V là mã biến lớn nhất, tạm tK dùng slot V+1+K. Giới hạn locals bằng 1+V+số tạm. Mỗi mẫu TAC bắt đầu và kết thúc với stack rỗng; cả hai đường hợp của phép so sánh mang đúng một int. Backend lấy đỉnh lớn nhất trong các mẫu để ghi giới hạn stack.

## Dấu vết nghiệm thu

Trong [shadow_do.upl](../../samples/shadow_do/shadow_do.upl), x ngoài và x trong nhánh then liên kết với v1 và v2. [TAC](../../samples/shadow_do/shadow_do.tac) in v2 trước, rồi mới in v1. Biến run dùng v3 và kết quả so sánh dùng t0. Vì vậy [Jasmin](../../samples/shadow_do/UplMain.j) dùng 5 locals và stack tối đa 2. JVM in bốn dòng lần lượt là 3, 1, true, false. Bộ [control](../../samples/control) bổ sung vòng for, phép nhân và nhiều lần rẽ nhánh.

[Bằng chứng mục 6](section6-results.json) ghi từng đầu vào, kỳ vọng, stdout, stderr, mã thoát và kết luận cho 16 ca. Các ca chạy JVM dùng xác minh bytecode. Hai ca vòng lặp dài hoặc vô hạn chỉ nghiệm thu tới bước lắp ráp. Phạm vi bàn giao gồm ba phần bắt buộc; tối ưu hóa AST/TAC là phần điểm cộng chưa triển khai.
