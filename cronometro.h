#ifndef CRONOMETRO_H
#define CRONOMETRO_H

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 199309L
#endif

#ifdef _WIN32
#include <windows.h>
typedef LARGE_INTEGER Marca;

static Marca marca_agora(void)
{
    Marca m;
    QueryPerformanceCounter(&m);
    return m;
}

/* Tempo decorrido entre duas marcas, em milissegundos. */
static double marca_decorrido_ms(Marca ini, Marca fim)
{
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    return 1000.0 * (double)(fim.QuadPart - ini.QuadPart) / (double)freq.QuadPart;
}
#else
#include <time.h>
typedef struct timespec Marca;

static Marca marca_agora(void)
{
    Marca m;
    clock_gettime(CLOCK_MONOTONIC, &m);
    return m;
}

/* A subtracao e feita em inteiros para nao perder precisao em double. */
static double marca_decorrido_ms(Marca ini, Marca fim)
{
    double s  = (double)(fim.tv_sec - ini.tv_sec);
    double ns = (double)(fim.tv_nsec - ini.tv_nsec);
    return s * 1000.0 + ns / 1.0e6;
}
#endif

#endif
