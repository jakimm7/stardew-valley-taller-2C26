#ifndef __CONSTANTES_JUEGO_H__
#define __CONSTANTES_JUEGO_H__

namespace ConstantesJuego {
// Frecuencia de apariciones de minerales
inline constexpr const char* FREQ_CARBON = "alta";
inline constexpr const char* FREQ_LAPISLAZULI = "media";
inline constexpr const char* FREQ_PLATA = "baja";
inline constexpr const char* FREQ_ORO = "muy baja";

// Tiempo para conseguir un mineral
inline constexpr const char* TIEMPO_CARBON = "poco";
inline constexpr const char* TIEMPO_LAPISLAZULI = "medio";
inline constexpr const char* TIEMPO_PLATA = "alto";
inline constexpr const char* TIEMPO_ORO = "muy alto";

// Precio de minerales
inline constexpr int PRECIO_CARBON = 10;
inline constexpr int PRECIO_LAPISLAZULI = 40;
inline constexpr int PRECIO_PLATA = 50;
inline constexpr int PRECIO_ORO = 80;

// Tipo de combate
inline constexpr const char* CUERPO_A_CUERPO = "cuerpo a cuerpo";
inline constexpr const char* A_DISTANCIA = "a distancia";
inline constexpr const char* LANZA_LLAMAS = "lanza llamas";

// Dificultad de enemigo
inline constexpr const char* DIFICULTAD_FACIL = "fácil";
inline constexpr const char* DIFICULTAD_MEDIA = "media";
inline constexpr const char* DIFICULTAD_ALTA = "alta";
inline constexpr const char* DIFICULTAD_INMATABLE = "inmatable";

// Tipos de llama
inline constexpr const char* LLAMA_AZUL = "llama azul";
inline constexpr const char* LLAMA_VERDE = "llama verde";

// Cantidad de enemigos a spawnear
inline constexpr int GRUPO_DE_2 = 2;
inline constexpr int GRUPO_DE_3 = 3;
inline constexpr int GRUPO_DE_4 = 4;
inline constexpr int GRUPO_DE_5 = 5;
inline constexpr int GRUPO_DE_6 = 6;

// Estados de los cultivos
inline constexpr const char* ESTADO_BASE = "base";
inline constexpr const char* ESTADO_BUENO = "bueno";
inline constexpr const char* ESTADO_EXCELENTE = "excelente";
inline constexpr const char* ESTADO_INCREIBLE = "increible";
inline constexpr const char* ESTADO_PERFECTO = "perfecto";

// Multiplicadores de precio de los cultivos
inline constexpr float MULTIPLICADOR_BASE = 1.0f;
inline constexpr float MULTIPLICADOR_BUENO = 1.25f;
inline constexpr float MULTIPLICADOR_EXCELENTE = 2.0f;
inline constexpr float MULTIPLICADOR_INCREIBLE = 4.0f;
inline constexpr float MULTIPLICADOR_PERFECTO = 8.0f;

};  // namespace ConstantesJuego

#endif
