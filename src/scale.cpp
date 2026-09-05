#include "scale.h"

#include <stdio.h>
#include <math.h>
#include <assert.h>



/**
 * @brief Returns the scale factor
 * @param n    Scale number (0=1s/divider, 1=2s/div, 2=5s/div, 3=10s/div).
 * @return The time per grid divider (in seconds).
 */
double
scopeScale(int n)
{
    // Base 1-2-5 sequence
    static const double base[] = { 1.0, 2.0, 5.0 };

    int decade, step;
    if(n >= 0)
    {
        decade = n / 3;         // every 3 steps = x10 decade
        step = n % 3;
    }
    else
    {
        decade = (n-2) / 3;         // every 3 steps = x10 decade
        step = n - (decade*3);

    }

    //
    double v = base[step] * pow(10.0, decade);
    assert(v > 0.0);
    return v;
}


/**
 * @brief Returns the value as a string
 */
const char *
format_si(double v, double *val)
{
    if (v < 1e-6)
    {
        *val = v * 1e9;
        return "ns/div";
    }
    else if (v < 1e-3)
    {
        *val = v * 1e6;
        return "µs/div";
    }
    else if (v < 1)
    {
        *val = v * 1e3;
        return "ms/div";
    }
    else // if (v < 1e3)
    {
        *val = v;
        return "s/div";
    }
}




/**
 *
 * @brief Finds the closest scale number for a specific time/grid.
 * @param v         Time (in seconds) per major grid divider
 * @return scale number (-3=0.1s/div, -2=0.2s/div, -1=0.5s/div, 0=1s/divider, 1=2s/div, 2=5s/div, 3=10s/div).
 */
int
findScale(double v)
{
    //v *= 1.0e6;
    int n = 0;
    if(v <= 0.0)
        return 0;
    if(v < 1)
        n = log10(v)-1;
    else
        n = log10(v);
    double s = pow(10.0,n);
    double s2 = v/s;
    int x = 0;
    if(s2 < 1.5)
        x = 0;
    else if(s2 < 3.5)
        x = 1;
    else if(s2 < 7.5)
        x = 2;
    else
    {
        x = 0;
        n ++;
    }
    return 3*n+x;
}

#ifdef TEST_PROGRAM
int
main(void)
{
    printf("Oscilloscope Volts/Div scale values (starting at 1 mV/div):\n\n");

    for (int i = 0; i < 18; i++)
    {
        double v, scaled;
        v = scope_scale(i);
        const char *unit = format_si(v, &scaled);
        printf("Step %2d: %7.3f %s\n", i, scaled, unit);
    }

    {
        double scaled;
        double vValues[] = {0.012, 0.019, 0.022, 49.0, 99.0, 101.0};
        for(int i = 0;i < sizeof(vValues)/sizeof(vValues[0]);i++)
        {
            double v = vValues[i];
            int n = findScale(v);

            const char *unit = format_si(scope_scale(n), &scaled);
            printf("%.4f =>  %2d: %7.3f %s\n", v, n, scaled, unit);
        }
    }

    return 0;
}
#endif

