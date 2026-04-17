#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <cmath>
#include "SCSCL.h" // Makefile znajdzie to w SCservo/

SCSCL sc;
#define ID_X 2
#define ID_Y 1
const float KROK = 5.0;

void prezentacja();
void aktualizujSerwa();
void save_pos(float x, float y) {
    FILE *f = fopen("pos.txt", "w");
    if (f) { fprintf(f, "%f %f", x, y); fclose(f); }
}

void load_pos(float *x, float *y) {
    FILE *f = fopen("pos.txt", "r");
    if (f && fscanf(f, "%f %f", x, y) == 2) { fclose(f); }
    else { *x = 0; *y = 0; if(f) fclose(f); }
}

int deg2sig(float stopnie, int id) {
    if(id == 1) return (int)round(540 + (stopnie * (1023.0 / 300.0)));
    else if(id == 2) return (int)round(475 + (stopnie * (1023.0 / 300.0)));
    return 512;
}

int main(int argc, char* argv[]) {
    if (argc < 2) return 1;
    char klawisz = tolower(argv[1][0]);

    float posX, posY;
    load_pos(&posX, &posY);

    if (sc.beginSerial("/dev/serial0", 115200) < 0) return 1;

    switch (klawisz) {
        case 'p': prezentacja(); break;
        case 'w': posY += KROK; break;
        case 's': posY -= KROK; break;
        case 'a': posX -= KROK; break;
        case 'd': posX += KROK; break;
        case ' ': posX = 0; posY = 0; break;
    }

    // Limity
    if (posX < -90) posX = -90; if (posX > 90) posX = 90;
    if (posY < -72) posY = -72; if (posY > 30) posY = 30;

    sc.WritePos(ID_X, deg2sig(posX, ID_X), 0, 1500);
    sc.WritePos(ID_Y, deg2sig(posY, ID_Y), 0, 1500);
    
    save_pos(posX, posY);
    sc.closeSerial();
    return 0;
}
void aktualizujSerwa(int x, int y) {
  sc.WritePos(ID_X, deg2sig(x, ID_X), 0, 800);
  sc.WritePos(ID_Y, deg2sig(y, ID_Y), 0, 800);
}

void prezentacja() {
  printf("Uruchamiam prezentacje...\n");
  int posX, posY;

  // 1. Powrót do centrum
  posX = 0; posY = 0;
  aktualizujSerwa(posX, posY);
  //usleep_ms(1000);

  // 2. Ruch w osi X (lewo-prawo)
  posX = -90; aktualizujSerwa(posX, posY); //usleep_ms(1200);
  posX = 90;  aktualizujSerwa(posX, posY); //usleep_ms(1200);
  posX = 0;   aktualizujSerwa(posX, posY); //usleep_ms(800);

  // 3. Ruch w osi Y (góra-dół) zgodnie z Twoimi limitami
  posY = 30;  aktualizujSerwa(posX, posY); //usleep_ms(800);
  posY = -72; aktualizujSerwa(posX, posY); //usleep_ms(1200);
  posY = 0;   aktualizujSerwa(posX, posY); //usleep_ms(800);

  // 4. Ruch po okręgu/kwadracie (obie osie naraz)
  posX = -90; posY = 30;  aktualizujSerwa(posX, posY); //usleep_ms(1200);
  posX = 90;  posY = 30;  aktualizujSerwa(posX, posY); //usleep_ms(1200);
  posX = 90;  posY = -72; aktualizujSerwa(posX, posY); //usleep_ms(1200);
  posX = -90; posY = -72; aktualizujSerwa(posX, posY); //usleep_ms(1200);

  // 5. Powrót do startu
  posX = 0; posY = 0;
  aktualizujSerwa(posX, posY);
  printf("Prezentacja zakonczona.\n");
}

