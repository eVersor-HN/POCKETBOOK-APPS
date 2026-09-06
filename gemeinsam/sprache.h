/* Zweisprachigkeit: Deutsch im Quelltext, Englisch aus einer Tabelle.
 *
 * Jede Beschriftung steht im Programm auf Deutsch und laeuft durch T().
 * Ist das Geraet auf Englisch (oder irgendeine andere Sprache ausser
 * Deutsch) gestellt, liefert T() die englische Fassung aus der Tabelle;
 * fehlt ein Eintrag, bleibt es beim deutschen Text. So laesst sich das
 * Programm lesen wie einsprachig geschrieben, und nichts geht verloren.
 *
 * Jede App bringt ihre eigene Tabelle mit und meldet sie beim Start an:
 *
 *     static const char *TAB[][2] = { {"Neu", "New"}, ... };
 *     sprache_tabelle(TAB, sizeof TAB / sizeof TAB[0]);
 *
 * Die gemeinsamen Woerter (Zurück, Weiter, Löschen ...) stehen in sprache.c.
 */
#ifndef SPRACHE_H
#define SPRACHE_H

const char *T(const char *deutsch);
void sprache_tabelle(const char *(*tabelle)[2], int anzahl);
int  sprache_englisch(void);

#endif
