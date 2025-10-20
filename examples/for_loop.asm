START:
    LD A 0
    MOV [100], A ; x = 0
    MOV [101], A ; i = 0
    JMP CHECK

BODY:
    MOV A, [100] ; (A = x)
    MOV B, [101] ; (B = i)
    ADD A, B     ; (x + i)
    MOV [100], A ; (x = x + i)
    INC B
    MOV [101], B ; (i = i + 1)

CHECK:
    MOV A, [101] ; (A = i)
    CMP 10
    BLT BODY     ; if (i < 10) goto BODY
    MOV A, [100] ; (A = x)

