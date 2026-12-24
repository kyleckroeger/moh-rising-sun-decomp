# Independent floating constants. The assembler labels distinguish
# repeated local compiler symbols, including the two unrelated @161s.
.macro scalar label, precision, number
    .section .rwconst.\label,"aw",@progbits
    .globl \label
    .type \label,@object
\label:
    .\precision \number
    .size \label,.-\label
.endm

scalar half_177, double, 0.5
scalar three_178, double, 3.0
scalar negative_limit_179, float, -1.0e18
scalar one_27, float, 1.0
scalar max_u24_219, float, 16777215.0
scalar half_190, float, 0.5
scalar three_191, float, 3.0
scalar two_206, float, 2.0
scalar minus_two_215, float, -2.0
scalar minus_one_227, float, -1.0
scalar radians_per_degree_230, float, 0.017453292519943295
scalar three_205, float, 3.0
scalar zero_113, float, 0.0
scalar half_114, double, 0.5
scalar three_115, double, 3.0
scalar one_116, float, 1.0
scalar half_118, float, 0.5
scalar three_119, float, 3.0
scalar two_161, float, 2.0
scalar zero_160, float, 0.0
scalar half_161, double, 0.5
scalar three_162, double, 3.0
# 2^52 + 2^31, the bias for signed integer conversion.
scalar signed_bias_164, double, 4503601774854144.0
