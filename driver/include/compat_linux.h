/* ============================================================================
 * compat_linux.h - Cabecalhos do Linux usados por input.c e acel.c
 *
 * Em Linux (a DE1-SoC, o cross-compilador arm-linux-gnueabihf, o WSL) usa os
 * cabecalhos do sistema: <linux/input.h>, <linux/i2c-dev.h> e <sys/ioctl.h>.
 * Onde eles nao existem (por exemplo, o IntelliSense ou um gcc do Windows no
 * editor), define apenas o minimo necessario, com os mesmos valores.
 *
 * Esta copia so serve para o editor e para checar a sintaxe: o programa e
 * compilado e executado no Linux da placa, onde valem os cabecalhos reais.
 * Defina COP_FORCE_COMPAT para forcar o uso das definicoes abaixo (testes).
 * ========================================================================== */
#ifndef COMPAT_LINUX_H
#define COMPAT_LINUX_H

#include <stdint.h>

/* Usa os cabecalhos do sistema se estivermos em Linux e eles existirem */
#if defined(__linux__) && !defined(COP_FORCE_COMPAT)
#  if defined(__has_include)
#    if __has_include(<linux/input.h>) && __has_include(<linux/i2c-dev.h>) && __has_include(<sys/ioctl.h>)
#      define COP_SYSTEM_HEADERS 1
#    endif
#  else
#    define COP_SYSTEM_HEADERS 1      /* gcc antigo (< 5): no Linux, assume que existem */
#  endif
#endif

#if defined(COP_SYSTEM_HEADERS)

#  include <linux/i2c-dev.h>
#  include <linux/input.h>
#  include <sys/ioctl.h>

#else  /* ---- definicoes minimas (mesmos valores dos cabecalhos do kernel) ---- */

#  include <fcntl.h>

/* struct input_event na ABI do kernel em ARM de 32 bits: 16 bytes */
struct input_event {
    struct { int32_t tv_sec; int32_t tv_usec; } time;
    uint16_t type;
    uint16_t code;
    int32_t  value;
};
#  define input_event_sec   time.tv_sec     /* como nos cabecalhos do kernel */
#  define input_event_usec  time.tv_usec

/* Tipos de evento */
#  define EV_SYN        0x00
#  define EV_KEY        0x01
#  define EV_REL        0x02
#  define EV_REP        0x14
#  define SYN_REPORT    0

/* Teclas e botoes */
#  define KEY_ESC       1
#  define KEY_ENTER     28
#  define KEY_A         30
#  define KEY_D         32
#  define KEY_SPACE     57
#  define KEY_P         25
#  define KEY_W         17
#  define KEY_S         31
#  define KEY_UP        103
#  define KEY_DOWN      108
#  define KEY_LEFT      105
#  define KEY_RIGHT     106
#  define BTN_LEFT      0x110
#  define BTN_RIGHT     0x111

/* Eixos relativos */
#  define REL_X         0x00
#  define REL_Y         0x01

/* i2c-dev */
#  define I2C_SLAVE        0x0703
#  define I2C_SLAVE_FORCE  0x0706
extern int ioctl(int fd, unsigned long request, ...);

/* Flags de open() que nao existem em todos os sistemas */
#  ifndef O_NONBLOCK
#    define O_NONBLOCK  04000
#  endif
#  ifndef O_CLOEXEC
#    define O_CLOEXEC   02000000
#  endif

#endif /* COP_SYSTEM_HEADERS */

#endif /* COMPAT_LINUX_H */
