#ifndef JARBRIS_AUDIO_H
#define JARBRIS_AUDIO_H

/* Camada de plataforma (SDL). Fora de src/core/ por design (docs/01 §1).
 * Implementação real: audio entra na sua etapa (input=E10, render=E03,
 * anim=E12, audio=E12, storage=E11). Stub da E01 abaixo. */

void audio_stub(void);

#endif /* JARBRIS_AUDIO_H */
