    AREA    |.text|, CODE, READONLY
    THUMB
    PRESERVE8

    EXPORT  JumpApp

;被调用的时候R0的地址已经被赋值了

JumpApp     PROC        ; R0 自动包含 addr 参数（ARM AAPCS调用约定）
            LDR  SP,[R0,#0]      ; Set stack pointer
            LDR  PC,[R0,#4]      ; Jump to application
             ENDP

    END
