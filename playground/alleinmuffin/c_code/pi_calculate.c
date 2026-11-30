#include <stdio.h>
#include <math.h>

int main(void) {
    double sum = 0.0;
    double term = 1.0;
    int denominator = 1;
    int sign = 1;

    while (fabs(term) >= 1e-8) {
        term = sign * (1.0 / denominator);
        sum += term;
        sign = -sign;
        denominator += 2;
    }

    double pi = 4 * sum;
    printf("PI=%7.5f\n", pi);

    return 0;
}