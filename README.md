# Trình biên dịch UPL

Compiler viết bằng C, dùng Flex và Bison để dựng AST, kiểm tra ngữ nghĩa, sinh TAC có kiểu và dịch TAC sang Jasmin để chạy trên JVM.

## Kiến trúc

| Thành phần | Vai trò |
|---|---|
| [src/main.c](src/main.c) | Điều phối bốn chế độ CLI, quản lý tệp đầu vào và vòng đời AST/TAC. |
| [src/frontend](src/frontend) | Lexer, parser, AST, bảng ký hiệu và luật kiểu. |
| [src/ir](src/ir) | Chuyển AST đã kiểm tra thành quadruple và xuất TAC. |
| [src/backend](src/backend) | Ánh xạ toán hạng TAC sang slot JVM, chọn lệnh Jasmin và tính giới hạn stack. |
| [tools](tools) | Công cụ xem token của BTL01. |
| [samples/control](samples/control) | Một bộ UPL, TAC, Jasmin, class và stdout kỳ vọng dùng chung cho kiểm thử. |

## Build và chạy

Cần GCC, Flex, Bison và GNU Make 4.3 trở lên với shell POSIX. Trên Windows, chạy trong MSYS2 UCRT64. Cài các gói bằng `pacman -S --needed mingw-w64-ucrt-x86_64-gcc make flex bison`. Bản Windows biên dịch sẵn có trong [GitHub Releases](https://github.com/hoang-van-duong-ux/upl-compiler/releases).

```sh
make -j
build/bin/lextest examples/ex1_de_bai.upl
build/bin/upl samples/control/control.upl
build/bin/upl --check samples/control/control.upl
build/bin/upl --tac samples/control/control.upl
build/bin/upl --jasmin samples/control/control.upl > build/UplMain.j
```

Để lắp ráp, tải [Jasmin 3.0.3 kèm phụ thuộc](https://repo.maven.apache.org/maven2/ca/mcgill/sable/jasmin/3.0.3/jasmin-3.0.3-jar-with-dependencies.jar) và đặt biến môi trường `JASMIN_JAR` thành đường dẫn tới tệp JAR. Chạy từ thư mục gốc với Java trong PATH.

```sh
java -jar "$JASMIN_JAR" -d build build/UplMain.j
java -Xverify:all -cp build UplMain
make test
make test-jvm
```

Các target test dùng Python 3. Có thể đặt `PYTHON=python` khi gọi make. Đối chiếu đầu ra với [expected.txt](samples/control/expected.txt). Xem [đặc tả BTL02](docs/btl02/BTL02_DAC_TA_TRIEN_KHAI.md) và [tài liệu BTL01](docs/btl01).
