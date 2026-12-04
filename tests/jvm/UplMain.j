.class public UplMain
.super java/lang/Object

.method public static main([Ljava/lang/String;)V
    .limit stack 2
    .limit locals 13
    ldc 0
    istore 1
    ldc 0
    istore 2
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 2
    invokevirtual java/io/PrintStream/println(Z)V
    ldc 0
    istore 3
L0:
    ldc 3
    iload 3
    if_icmpgt True5
    iconst_0
    goto Join5
True5:
    iconst_1
Join5:
    istore 5
    iload 5
    ifne Next6
    goto_w L1
Next6:
    iload 3
    ldc 1
    if_icmpeq True7
    iconst_0
    goto Join7
True7:
    iconst_1
Join7:
    istore 6
    iload 6
    ifne Next8
    goto_w L2
Next8:
    iload 3
    ldc 3
    imul
    istore 7
    iload 7
    istore 4
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 4
    invokevirtual java/io/PrintStream/println(I)V
    goto_w L3
L2:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 3
    invokevirtual java/io/PrintStream/println(I)V
L3:
    iload 1
    ldc 1
    iadd
    istore 8
    iload 8
    istore 1
    iload 3
    ldc 1
    iadd
    istore 9
    iload 9
    istore 3
    goto_w L0
L1:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 1
    invokevirtual java/io/PrintStream/println(I)V
L4:
    iload 1
    ldc 1
    iadd
    istore 10
    iload 10
    istore 1
    ldc 5
    iload 1
    if_icmpgt True26
    iconst_0
    goto Join26
True26:
    iconst_1
Join26:
    istore 11
    iload 11
    ifne Next27
    goto_w L5
Next27:
    goto_w L4
L5:
    iload 1
    ldc 5
    if_icmpge True30
    iconst_0
    goto Join30
True30:
    iconst_1
Join30:
    istore 12
    iload 12
    ifne Next31
    goto_w L6
Next31:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    ldc 1
    invokevirtual java/io/PrintStream/println(Z)V
L6:
L7:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 1
    invokevirtual java/io/PrintStream/println(I)V
    ldc 0
    ifne Next36
    goto_w L8
Next36:
    goto_w L7
L8:
L9:
    iload 2
    ifne Next40
    goto_w L10
Next40:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    ldc 999
    invokevirtual java/io/PrintStream/println(I)V
    goto_w L9
L10:
    return
.end method
