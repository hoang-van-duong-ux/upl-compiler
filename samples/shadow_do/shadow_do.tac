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
