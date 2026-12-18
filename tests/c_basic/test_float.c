#include <stdio.h>
#include <math.h>

void test_float(float n) {
    printf("Test float for %f\n", n);
    float s = sinf(n);
    float c = cosf(n);
    float sc = s*c;
    printf("sin: %f, cos: %f\n", s, c);
    printf("sin*cos: %f\n", sc);
    printf("sin*cos + n: %f\n", sc + n);
    printf("sin/cos: %f\n", s/c);
    printf("n to double: %lf\n", (double)n);
    printf("exit float\n");
}
void test_double(double n) {
    printf("Test double for %lf\n", n);
    double s = sin(n);
    double c = cos(n);
    double sc = s*c;
    printf("sin: %lf, cos: %lf\n", s, c);
    printf("sin*cos: %lf\n", sc);
    printf("sin*cos + n: %lf\n", sc + n);
    printf("sin/cos: %lf\n", s/c);
    printf("n to float: %f\n", (float)n);
    printf("exit double\n");
}

int main() {
    test_float(2.f);
    test_double(2.f);
    printf("exit\n");
    return 0;
}