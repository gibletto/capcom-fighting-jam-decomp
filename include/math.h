/* The C library's maths routines (newlib's libm, lib/). */
#ifndef MATH_H
#define MATH_H

double atan2(double y, double x);
double fabs(double x);
double log(double x);
double sqrt(double x);
int isinf(double x);
int isnan(double x);
double atan(double x);
double floor(double x);
float copysignf(float x, float y);
float cosf(float x);
float fabsf(float x);
float floorf(float x);
float scalbnf(float x, int n);
float sqrtf(float x);
float tanf(float x);

/* infinity, as a double */
union __dmath {
    unsigned int i[2];
    double d;
};
extern const union __dmath __infinity[];
#define HUGE_VAL (__infinity[0].d)

#endif
