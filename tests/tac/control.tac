v1 = 0
v2 = false
print v2
v3 = 0
L0:
t0 = 3 > v3
ifFalse t0 goto L1
t1 = v3 == 1
ifFalse t1 goto L2
t2 = v3 * 3
v4 = t2
print v4
goto L3
L2:
print v3
L3:
t3 = v1 + 1
v1 = t3
t4 = v3 + 1
v3 = t4
goto L0
L1:
print v1
L4:
t5 = v1 + 1
v1 = t5
t6 = 5 > v1
ifFalse t6 goto L5
goto L4
L5:
t7 = v1 >= 5
ifFalse t7 goto L6
print true
L6:
L7:
print v1
ifFalse false goto L8
goto L7
L8:
L9:
ifFalse v2 goto L10
print 999
goto L9
L10:
