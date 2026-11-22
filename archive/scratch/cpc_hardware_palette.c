// Tabla de conversión completa: Índice CPC (0-26) -> Valor SMS
const unsigned char cpc_hardware_palette[27] = {
    0x00, // 0:  Negro           (R0 G0 B0)
    0x03, // 1:  Azul            (R0 G0 B1) -> SMS Azul Oscuro
    0x30, // 2:  Azul Brillante  (R0 G0 B2) -> SMS Azul Vivo
    0x02, // 3:  Rojo            (R1 G0 B0) -> SMS Rojo Oscuro
    0x03, // 4:  Magenta         (R1 G0 B1) -> SMS Magenta Oscuro
    0x32, // 5:  Malva           (R1 G0 B2)
    0x03, // 6:  Rojo Brillante  (R2 G0 B0) -> SMS Rojo Vivo
    0x07, // 7:  Púrpura         (R2 G0 B1)
    0x33, // 8:  Magenta Brillo  (R2 G0 B2)
    0x08, // 9:  Verde           (R0 G1 B0) -> SMS Verde Oscuro
    0x0B, // 10: Cian            (R0 G1 B1) -> SMS Cian Oscuro
    0x38, // 11: Azul Cielo      (R0 G1 B2)
    0x0A, // 12: Amarillo        (R1 G1 B0) -> SMS Ocre
    0x0F, // 13: Blanco (Gris)   (R1 G1 B1) -> SMS Gris Claro
    0x3B, // 14: Azul Pastel     (R1 G1 B2)
    0x0B, // 15: Naranja         (R2 G1 B0)
    0x0F, // 16: Rosa            (R2 G1 B1) -> SMS Rosa/Piel
    0x3B, // 17: Magenta Pastel  (R2 G1 B2)
    0x0C, // 18: Verde Brillante (R0 G2 B0) -> SMS Verde Vivo
    0x0E, // 19: Verde Mar       (R0 G2 B1)
    0x3C, // 20: Cian Brillante  (R0 G2 B2)
    0x0E, // 21: Lima            (R1 G2 B0)
    0x0F, // 22: Verde Pastel    (R1 G2 B1)
    0x3E, // 23: Cian Pastel     (R1 G2 B2)
    0x0F, // 24: Amarillo Brillo (R2 G2 B0) -> SMS Oro
    0x0F, // 25: Amarillo Pastel (R2 G2 B1) -> SMS Crema
    0x3F  // 26: Blanco Brillante(R2 G2 B2) -> SMS Blanco Puro
};