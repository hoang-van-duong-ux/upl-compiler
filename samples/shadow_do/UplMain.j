.class public UplMain
.super java/lang/Object

.method public static main([Ljava/lang/String;)V
    .limit stack 2
    .limit locals 5
    ldc 1
    istore 1
    iload 1
    ldc 1
    if_icmpeq True1
    iconst_0
    goto Join1
True1:
    iconst_1
Join1:
    istore 4
    iload 4
    ifne Next2
    goto_w L0
Next2:
    ldc 3
    istore 2
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 2
    invokevirtual java/io/PrintStream/println(I)V
    goto_w L1
L0:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    ldc 0
    invokevirtual java/io/PrintStream/println(I)V
L1:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 1
    invokevirtual java/io/PrintStream/println(I)V
    ldc 1
    istore 3
L2:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 3
    invokevirtual java/io/PrintStream/println(Z)V
    ldc 0
    istore 3
    iload 3
    ifne Next14
    goto_w L3
Next14:
    goto_w L2
L3:
    getstatic java/lang/System/out Ljava/io/PrintStream;
    iload 3
    invokevirtual java/io/PrintStream/println(Z)V
    return
.end method
