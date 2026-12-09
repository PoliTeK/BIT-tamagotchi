// Simulatore: le opzioni di menuconfig usate dall'interfaccia, con i valori predefiniti del firmware
// (components/bsp/Kconfig e components/bit_core/Kconfig). Si possono cambiare da CMake con -D.
#pragma once

#define CONFIG_BIT_BOARD_AMOLED_132 1

#ifndef CONFIG_BIT_GOAL_MINUTES
#define CONFIG_BIT_GOAL_MINUTES 30
#endif

// Modalità demo: un giorno virtuale dura pochi minuti e un minuto di pratica pochi secondi
#ifndef CONFIG_BIT_DEMO_TIME
#define CONFIG_BIT_DEMO_TIME 1
#endif
#ifndef CONFIG_BIT_DEMO_DAY_S
#define CONFIG_BIT_DEMO_DAY_S 300
#endif
#ifndef CONFIG_BIT_DEMO_MINUTE_S
#define CONFIG_BIT_DEMO_MINUTE_S 6
#endif
