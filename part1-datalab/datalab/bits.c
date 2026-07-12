/* 
 * CS:APP Data Lab 
 * 
 * bits.c - Source file with your solutions to the Lab.
 */

#if 0
/*
 * Instructions to Students:
 *
 * STEP 1: Read the following instructions carefully.
 */
#endif

int sign(int x) {
    return (x >> 31) | (!!x);
}

int anyEvenBit(int x) {
    int evenBits = 0x55;
    evenBits = evenBits | (evenBits << 8);
    evenBits = evenBits | (evenBits << 16);
    return !!(x & evenBits);
}

int minusOne(void) {
    return ~0;
}

int bitMask(int highbit, int lowbit) {
    int ones = ~0;
    int left = ones << lowbit;
    int right = ones << highbit;
    int mask = (left ^ right) | (1 << highbit);
    int cond = (lowbit + ~highbit) >> 31;
    return mask & cond;
}

int getByte(int x, int n) {
    int shiftAmount = n << 3;
    return (x >> shiftAmount) & 0xFF;
}

int absVal(int x) {
    int signBit = x >> 31;
    return (x + signBit) ^ signBit;
}

int bitCount(int x) {
    // C89 Compliance: All variable declarations must be at the very top
    int mask1, mask2, mask4, mask8, mask16, count;

    mask1 = 0x55;
    mask1 = mask1 | (mask1 << 8);
    mask1 = mask1 | (mask1 << 16);
    
    mask2 = 0x33;
    mask2 = mask2 | (mask2 << 8);
    mask2 = mask2 | (mask2 << 16);
    
    mask4 = 0x0F;
    mask4 = mask4 | (mask4 << 8);
    mask4 = mask4 | (mask4 << 16);
    
    mask8 = 0xFF;
    mask8 = mask8 | (mask8 << 16);
    
    mask16 = 0xFF;
    mask16 = mask16 | (mask16 << 8);
    
    count = (x & mask1) + ((x >> 1) & mask1);
    count = (count & mask2) + ((count >> 2) & mask2);
    count = (count & mask4) + ((count >> 4) & mask4);
    count = (count & mask8) + ((count >> 8) & mask8);
    count = (count & mask16) + ((count >> 16) & mask16);
    
    return count;
}

int byteSwap(int x, int n, int m) {
    int shiftN = n << 3;
    int shiftM = m << 3;
    
    int byteN = (x >> shiftN) & 0xFF;
    int byteM = (x >> shiftM) & 0xFF;
    
    int diff = byteN ^ byteM;
    diff = (diff << shiftN) | (diff << shiftM);
    
    return x ^ diff;
}

int bang(int x) {
    int negX = ~x + 1;
    int combined = x | negX;
    int sign = combined >> 31;
    return sign + 1;
}

int tmin(void) {
    return 1 << 31;
}

int isLessOrEqual(int x, int y) {
    // C89 Compliance: Grouped declarations together before execution logic
    int signX = (x >> 31) & 1;
    int signY = (y >> 31) & 1;
    int yMinusX = y + (~x + 1);
    int signDiff = (yMinusX >> 31) & 1;
    
    int case1 = signX & !signY;
    int case2 = !(signX ^ signY) & !signDiff;
    
    return case1 | case2;
}

int divpwr2(int x, int n) {
    int sign = x >> 31;
    int bias = sign & ((1 << n) + ~0);
    return (x + bias) >> n;
}

int negate(int x) {
    return ~x + 1;
}

int greatestBitPos(int x) {
    int y;
    int isNegative;
    int posMask;
    
    // 1. Isolate the sign bit (1 if negative, 0 if positive)
    isNegative = (x >> 31) & 1;
    
    // 2. Perform the bit smear to fill all bits down to the right
    y = x;
    y = y | (y >> 1);
    y = y | (y >> 2);
    y = y | (y >> 4);
    y = y | (y >> 8);
    y = y | (y >> 16);
    
    // 3. Create a clean mask for positive numbers without using addition
    // If isNegative == 0, posMask becomes ~0 (all 1s). If 1, posMask becomes 0.
    posMask = ~isNegative + 1; // Wait, let's avoid addition entirely:
    // Better C89 bit trick: (isNegative ^ 1) shifted or just using bang:
    posMask = !isNegative;
    posMask = (posMask << 31) >> 31; // Arithmetic shift creates all 1s or all 0s
    
    // 4. Return TMin (0x80000000) if negative, or the isolated highest bit if positive
    return (isNegative << 31) | (posMask & (y ^ (y >> 1)));
}

int isPositive(int x) {
    return !((x >> 31) | (!x));
}