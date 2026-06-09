/*Si lo vas a compilar en la terminal ponlo asi:
g++ pacman.cpp -o pacman.exe -lallegro -lallegro_image -lallegro_font -lallegro_ttf -lallegro_audio -lallegro_acodec
 */

#include <allegro5/allegro.h> // Biblioteca principal de Allegro
#include <allegro5/allegro_image.h> // Para cargar imágenes
#include <allegro5/allegro_font.h> // Para cargar fuentes
#include <allegro5/allegro_ttf.h> // Para cargar fuentes TTF
#include <allegro5/allegro_audio.h> // Para cargar audio
#include <allegro5/allegro_acodec.h> // Para cargar formatos de audio adicionales
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
using namespace std;

const int FILAS = 25;
const int COLS = 40;
char **mapa = NULL; // Puntero doble para el mapa dinamico

bool poderActivo = false;
double tiempoPoder = 0;
bool bocaAbierta = true; // Para animar la boca
int recordPuntaje = 0;

enum Estado {
    MENU,
    JUGANDO,
    VER_RECORD
};

// Estructura para los fantasmas
struct Fantasma {
    int x, y;
    int direccion;
    bool activo; //Si esta vivo o muerto
    double respawnTime; //Tiempo en el que murio para saber cuando reaparecer
    int startX, startY; //Posicion para reaparecer
    ALLEGRO_BITMAP *normal; //Imagen del fantasma normal
    ALLEGRO_BITMAP *azul; //Imagen del fantasma azul cuando el poder esta activo
};

// Prototipos
void cargarMapa(FILE *arch);
void dibujarMapa(ALLEGRO_BITMAP *buffer, ALLEGRO_BITMAP *muro, ALLEGRO_BITMAP *comida, ALLEGRO_BITMAP *poder);
void pacman(ALLEGRO_BITMAP *pacbmp, ALLEGRO_BITMAP *buffer, int dir, int px, int py);
bool esMuro(int fila, int col);
bool gameover();
void moverFantasma(Fantasma &f, ALLEGRO_BITMAP *explosion, int px, int py, ALLEGRO_SAMPLE *sonidoFantasma, int puntuacion, ALLEGRO_SAMPLE *Gameover, bool &salir, bool &derrotaPorFantasma);
void cargarRecord();
void guardarRecord(int puntuacion);

/*Recuerda tener todos los archivos en tu lap, si vas a agregar nuevos, me los mandas por whats
ahi con el codigo actualizado*/
int main() {
    int direccion = -1, px = 30*10, py = 30*18; // Posición las multiplicada por 30 porque cada casilla del mapa es de 30x30 pixeles
    int puntuacion = 0;
    bool salir = false;
    bool derrotaPorFantasma = false; // Para saber si moriste por fantasma

    // Inicializamos allegro y los addons(sonido, imagenes, fuentes, etc)
    al_init();
    al_init_image_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_install_keyboard();
    al_install_audio();
    al_init_acodec_addon();
    al_reserve_samples(16);

    // Cargamos sonidos
    ALLEGRO_SAMPLE *Comer = al_load_sample("comer.wav");
    ALLEGRO_SAMPLE *ModoDiablo = al_load_sample("poder.wav");
    ALLEGRO_SAMPLE *FantasmaSample = al_load_sample("fantasma.wav");
    ALLEGRO_SAMPLE *Gameover = al_load_sample("gameover.wav");
    ALLEGRO_SAMPLE *Victoria = al_load_sample("victoria.wav");

    // Musica de fondo
    ALLEGRO_SAMPLE *musica = al_load_sample("musica.wav");
    ALLEGRO_SAMPLE_INSTANCE *Musica = al_create_sample_instance(musica);
    al_attach_sample_instance_to_mixer(Musica, al_get_default_mixer());// Para que se escuche la musica 
    al_set_sample_instance_playmode(Musica, ALLEGRO_PLAYMODE_LOOP);// Para que la musica se repita
    al_play_sample_instance(Musica);// Para que empiece a sonar la musica

    // Reservamos memoria dinamica para el mapa
    mapa = (char**)malloc(FILAS * sizeof(char*));
    for(int i = 0; i < FILAS; i++)
        mapa[i] = (char*)malloc(COLS * sizeof(char));

    // Cargamos mapa
    FILE *archivo = fopen("mapa.txt","r");
    if (!archivo) { cout << "No se pudo abrir el mapa, rip." << endl; return 1; }
    cargarMapa(archivo);
    fclose(archivo);

    ALLEGRO_DISPLAY *display = al_create_display(1200, 700);
    ALLEGRO_BITMAP *buffer = al_create_bitmap(1200, 700); // Buffer para dibujar el juego antes de mostrarlo en pantalla
    ALLEGRO_BITMAP *muro = al_load_bitmap("muro.bmp");
    ALLEGRO_BITMAP *pacbmp = al_load_bitmap("pacman.bmp");
    ALLEGRO_BITMAP *comida = al_load_bitmap("comida.bmp");
    ALLEGRO_BITMAP *poder = al_load_bitmap("comida.bmp");
    ALLEGRO_FONT *fuente = al_create_builtin_font();          // para la puntuación en juego
    ALLEGRO_FONT *fuenteGrande = al_load_ttf_font("Pixeled.ttf", 48, 0); // titulo
    ALLEGRO_FONT *fuenteMenu   = al_load_ttf_font("Pixeled.ttf", 24, 0); // opciones
    ALLEGRO_BITMAP *explosion = al_load_bitmap("explosion.bmp");

    // Inicializamos fantasmas con calloc para reservar memoria dinamica
    Fantasma *fantasmas = (Fantasma*)calloc(4, sizeof(Fantasma));

    fantasmas[0] = {30*1,  30*1,  0, true, 0, 30*1,  30*1,  al_load_bitmap("german.bmp"),   al_load_bitmap("fantasmaAzul.bmp")};
    fantasmas[1] = {30*5,  30*5,  0, true, 0, 30*5,  30*5,  al_load_bitmap("leonardo.bmp"), al_load_bitmap("fantasmaAzul.bmp")};
    fantasmas[2] = {30*8,  30*8,  0, true, 0, 30*8,  30*8,  al_load_bitmap("Guido.bmp"),    al_load_bitmap("fantasmaAzul.bmp")};
    fantasmas[3] = {30*12, 30*12, 0, true, 0, 30*12, 30*12, al_load_bitmap("hetor.bmp"),     al_load_bitmap("fantasmaAzul.bmp")};

    ALLEGRO_EVENT_QUEUE *queue = al_create_event_queue();
    al_register_event_source(queue, al_get_keyboard_event_source());

    cargarRecord();
    Estado estado = MENU;

    // Ciclo principal del juego
    while (!salir) {

        // Cargamos el menu principal
        if(estado == MENU) {
            al_set_target_backbuffer(display);
            al_clear_to_color(al_map_rgb(0,0,0));
            al_draw_text(fuenteGrande, al_map_rgb(255,255,0),   625, 150, ALLEGRO_ALIGN_CENTER, "PAC-MAN"); //Titulo del menu
            al_draw_text(fuenteMenu,   al_map_rgb(255,255,255), 625, 300, ALLEGRO_ALIGN_CENTER, "1 - JUGAR");
            al_draw_text(fuenteMenu,   al_map_rgb(255,255,255), 625, 350, ALLEGRO_ALIGN_CENTER, "2 - VER RECORD");
            al_draw_text(fuenteMenu,   al_map_rgb(255,255,255), 625, 400, ALLEGRO_ALIGN_CENTER, "ESC - SALIR");
            al_flip_display();

            ALLEGRO_EVENT ev;
            al_wait_for_event(queue, &ev);
            if(ev.type == ALLEGRO_EVENT_KEY_DOWN){
                if(ev.keyboard.keycode == ALLEGRO_KEY_1)           estado = JUGANDO;
                else if(ev.keyboard.keycode == ALLEGRO_KEY_2)      estado = VER_RECORD;
                else if(ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) salir = true;
            }
            continue;
        }

        //Cargamos la pantalla de record
        if(estado == VER_RECORD) {
            al_set_target_backbuffer(display);
            al_clear_to_color(al_map_rgb(0,0,0));
            al_draw_text(fuenteGrande, al_map_rgb(255,255,0),   625, 200, ALLEGRO_ALIGN_CENTER, "RECORD");
            al_draw_textf(fuenteMenu,  al_map_rgb(255,255,255), 625, 320, ALLEGRO_ALIGN_CENTER, "Puntuacion: %d", recordPuntaje);
            al_draw_text(fuenteMenu,   al_map_rgb(180,180,180), 625, 400, ALLEGRO_ALIGN_CENTER, "ESC - VOLVER");
            al_flip_display();

            ALLEGRO_EVENT ev;
            al_wait_for_event(queue, &ev);
            if(ev.type == ALLEGRO_EVENT_KEY_DOWN)
                if(ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) estado = MENU; // Volver al menu
            continue;
        }

        al_set_target_bitmap(buffer); // Dibujamos el juego en el buffer
        al_clear_to_color(al_map_rgb(0,0,0));

        ALLEGRO_EVENT ev; // Procesamos eventos de teclado para cambiar la dirección
        if (al_get_next_event(queue, &ev)) {
            if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
                if(ev.keyboard.keycode == ALLEGRO_KEY_RIGHT){ direccion=1; }
                else if(ev.keyboard.keycode == ALLEGRO_KEY_LEFT){ direccion=0; }
                else if(ev.keyboard.keycode == ALLEGRO_KEY_UP){ direccion=2; }
                else if(ev.keyboard.keycode == ALLEGRO_KEY_DOWN){ direccion=3; }
                else if(ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE){ estado = MENU; continue; }
            }
        }

        int fila = py / 30;
        int col  = px / 30;

        // Movimiento de Pac-Man
        bool seMovio = false; // Para saber si se movio y asi animar la boca
        // Verificamos si hay algun muro y si no hay se mueve
        if(direccion==0){ if(!esMuro(fila, col-1)){ px -= 30; seMovio = true; } }
        else if(direccion==1){ if(!esMuro(fila, col+1)){ px += 30; seMovio = true; } }
        else if(direccion==2){ if(!esMuro(fila-1, col)){ py -= 30; seMovio = true; } }
        else if(direccion==3){ if(!esMuro(fila+1, col)){ py += 30; seMovio = true; } }

        if(seMovio) bocaAbierta = !bocaAbierta;

        // Comer comida
        if(mapa[fila][col] == '0'){
            mapa[fila][col] = ' '; // Comida desaparece
            puntuacion += 10;
            al_play_sample(Comer, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL); // Sonido de comer
        }

        // Activar poder
        if(mapa[fila][col] == '2'){
            mapa[fila][col] = ' ';
            puntuacion += 50;
            poderActivo = true;
            tiempoPoder = al_get_time();
            al_play_sample(ModoDiablo, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
        }

        // Atajo del mapa
        if(px <= -30){ px = 540; } else if(px >= 570){ px = 0; }

        dibujarMapa(buffer, muro, comida, poder);
        pacman(pacbmp, buffer, direccion, px, py);

        // Mover fantasmas
        for(int i=0; i<4; i++){
            moverFantasma(fantasmas[i], explosion, px, py, FantasmaSample, puntuacion, Gameover, salir, derrotaPorFantasma);
        }

        al_draw_textf(fuente, al_map_rgb(255,255,255), 10, 10, 0, "Score: %d", puntuacion);

        al_set_target_backbuffer(display);
        al_draw_bitmap(buffer, 0, 0, 0);
        al_flip_display();

        al_rest(0.15);

        // Pantalla de victoria si se comio toda la comida
        if(gameover()){
            al_set_target_backbuffer(display);
            al_clear_to_color(al_map_rgb(0,0,0));
            al_draw_text(fuenteGrande, al_map_rgb(0,255,0),     625, 250, ALLEGRO_ALIGN_CENTER, "Felcidades Ganaste!");
            al_draw_textf(fuenteMenu,  al_map_rgb(255,255,255), 625, 350, ALLEGRO_ALIGN_CENTER, "Puntuacion total: %d", puntuacion);
            al_flip_display();
            al_play_sample(Victoria, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
            al_rest(5.0);
            salir = true;
        }

        // Creo que se entiende para que es esto, pero pus es el tiempo del power
        if(poderActivo && (al_get_time() - tiempoPoder > 10)){ poderActivo = false; }

        //para mostrar el game over si moriste por fantasma, y para resetear todo si quieres volver a jugar despues de morir o ganar
        if(salir || derrotaPorFantasma){
            // Mostrar pantalla de Game Over si moriste por fantasma
            if(derrotaPorFantasma){
                al_set_target_backbuffer(display);
                al_clear_to_color(al_map_rgb(0,0,0));
                al_draw_text(fuenteGrande, al_map_rgb(255,0,0),    625, 250, ALLEGRO_ALIGN_CENTER, "GAME OVER");
                al_draw_textf(fuenteMenu,  al_map_rgb(255,255,255), 625, 350, ALLEGRO_ALIGN_CENTER, "Puntuacion total: %d", puntuacion);
                al_flip_display();
                al_play_sample(Gameover, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
                al_rest(5.0);
            }

            guardarRecord(puntuacion);

            // Resetear todo para si vuelve a jugar
            puntuacion = 0;
            direccion = -1;
            px = 30*10; py = 30*18;
            derrotaPorFantasma = false;
            bocaAbierta = true;
            poderActivo = false;
            salir = false;

            // Recargamos el mapa, primero liberamos y volvemos a reservar para limpiar bien
            for(int i = 0; i < FILAS; i++) free(mapa[i]);
            free(mapa);
            mapa = (char**)malloc(FILAS * sizeof(char*));
            for(int i = 0; i < FILAS; i++)
                mapa[i] = (char*)malloc(COLS * sizeof(char));
            FILE *archivo2 = fopen("mapa.txt","r");
            cargarMapa(archivo2);
            fclose(archivo2);

            // Reiniciamos a los fantasmas usando memoria dinamica ya reservada
            fantasmas[0] = {30*1,  30*1,  0, true, 0, 30*1,  30*1,  fantasmas[0].normal, fantasmas[0].azul};
            fantasmas[1] = {30*5,  30*5,  0, true, 0, 30*5,  30*5,  fantasmas[1].normal, fantasmas[1].azul};
            fantasmas[2] = {30*8,  30*8,  0, true, 0, 30*8,  30*8,  fantasmas[2].normal, fantasmas[2].azul};
            fantasmas[3] = {30*12, 30*12, 0, true, 0, 30*12, 30*12, fantasmas[3].normal, fantasmas[3].azul};

            estado = MENU;
        }
    }

    // Liberamos la memoria dinamica del mapa
    for(int i = 0; i < FILAS; i++) free(mapa[i]);
    free(mapa);

    // Liberar bitmaps
    al_destroy_bitmap(buffer);
    al_destroy_bitmap(muro);
    al_destroy_bitmap(pacbmp);
    al_destroy_bitmap(comida);
    al_destroy_bitmap(poder);
    al_destroy_bitmap(explosion);
    for(int i=0; i<4; i++){
        al_destroy_bitmap(fantasmas[i].normal);
        al_destroy_bitmap(fantasmas[i].azul);
    }

    // Liberamos la memoria dinamica de los fantasmas
    free(fantasmas);

    // Liberar fuentes
    al_destroy_font(fuente);
    al_destroy_font(fuenteGrande);
    al_destroy_font(fuenteMenu);

    // Liberar sonidos
    al_destroy_sample(Comer);
    al_destroy_sample(ModoDiablo);
    al_destroy_sample(FantasmaSample);
    al_destroy_sample(Gameover);
    al_destroy_sample(Victoria);
    al_destroy_sample(musica);
    al_destroy_sample_instance(Musica);

    // Liberar display y cola de eventos
    al_destroy_display(display);
    al_destroy_event_queue(queue);
    return 0;
}



void cargarMapa(FILE *arch) {
    int fila = 0, col = 0;
    int c; // Leemos el mapa caracter por caracter para cargarlo en la matriz
    while ((c = fgetc(arch)) != EOF) {
        if (c == '\n') { fila++; col = 0; }
        else { mapa[fila][col] = c; col++; }
    }
}

void dibujarMapa(ALLEGRO_BITMAP *buffer, ALLEGRO_BITMAP *muro, ALLEGRO_BITMAP *comida, ALLEGRO_BITMAP *poder) {
    for (int fila = 0; fila < FILAS; fila++) {
        for (int col = 0; col < COLS; col++) {
            if (mapa[fila][col] == '1') {
                // dibuja los muros que me robe del mario bros
                al_draw_scaled_bitmap(muro, 0, 0, 1184, 1184,//Tamaño de la imagen original
                                      col * 30, fila * 30,
                                      30, 30, 0);//Tamaño en la que se va a dibujar(aplica para todas las imagenes, osea no todas sino para personailizar)
            } else if (mapa[fila][col] == '0') {
                // dibuja la comida que igual me robe del mario
                al_draw_scaled_bitmap(comida, 0, 0, 256, 256,
                                      col * 30 + 6, fila * 30 + 6, //Le sumo 6 para que se medio centre
                                      10, 10, 0);
            } else if (mapa[fila][col] == '2') {
                // dibuja el poderr, usamos la misma imagen de la ocmida pero mas grande
                al_draw_scaled_bitmap(poder, 0, 0, 256, 256,
                                      col * 30 + 3, fila * 30 + 3,
                                      20, 20, 0);
            }
        }
    }
}

void pacman(ALLEGRO_BITMAP *pacbmp, ALLEGRO_BITMAP *buffer, int dir, int px, int py) {
    int frame;
    if(!bocaAbierta){
        frame = 4; // para que cierre la boca al moverse
    } else {
        if      (dir == 0) frame = 0; // izquierda
        else if (dir == 1) frame = 1; // derecha
        else if (dir == 2) frame = 3; // arriba
        else if (dir == 3) frame = 2; // abajo
        else               frame = 4;
    }

    al_draw_scaled_bitmap(pacbmp,
                          frame * 90, 0, 90, 119,
                          px, py, 30, 30, 0); //recorta la imagen para mostrar solo la dirrecin que es
}

bool esMuro(int fila, int col) {
    return (mapa[fila][col] == '1'); // Si es un muro, no se puede pasar
}

bool gameover() {
    // Si no hay comida, se acaba el juego
    for(int row=0; row<FILAS; row++){
        for(int col=0; col<COLS; col++){
            if(mapa[row][col] == '0') return false; // Si aun hay comida,aun no se acaba
        }
    }
    return true;
}

void cargarRecord() {
    // Leemos el récord guardado en binario
    FILE *f = fopen("record.bin", "rb");
    if(f){ fread(&recordPuntaje, sizeof(int), 1, f); fclose(f); }
}

void guardarRecord(int puntuacion) {
    // Si la puntuación actual es mayor que el récord, lo actualizamos en binario
    if(puntuacion > recordPuntaje){
        recordPuntaje = puntuacion;
        FILE *f = fopen("record.bin", "wb");
        if(f){ fwrite(&recordPuntaje, sizeof(int), 1, f); fclose(f); }
    }
}

void moverFantasma(Fantasma &f, ALLEGRO_BITMAP *explosion, int px, int py,
                   ALLEGRO_SAMPLE *sonidoFantasma, int puntuacion,
                   ALLEGRO_SAMPLE *Gameover, bool &salir, bool &derrotaPorFantasma) {
    if(!f.activo){
        // Reaparecen después de 5 segundos
        if(al_get_time() - f.respawnTime > 5){
            f.x = f.startX;
            f.y = f.startY;
            f.activo = true;
        }
        return;
    }

    if(poderActivo){
        // Fantasma vulnerable
        al_draw_scaled_bitmap(f.azul, 0, 0,
                              al_get_bitmap_width(f.azul),
                              al_get_bitmap_height(f.azul),
                              f.x, f.y, 30, 30, 0);

        // Movimiento (solo cambia dirección si está bloqueado)
        bool bloqueado = false;
        if(f.direccion==0) bloqueado = esMuro(f.y/30, f.x/30-1);
        else if(f.direccion==1) bloqueado = esMuro(f.y/30, f.x/30+1); //Igual dividmos entre 30 porque cada casilla es de 30 pixeles, entonces asi sacamos la fila y columna en la que esta el fantasma
        else if(f.direccion==2) bloqueado = esMuro(f.y/30-1, f.x/30);
        else if(f.direccion==3) bloqueado = esMuro(f.y/30+1, f.x/30);

        if(bloqueado){
            int intentos = 0; //Esto es para intentar cambiar de dirección hasta encontrar una que no este bloqueada
            int nuevaDir = rand() % 4; //Lo hacemos aletorio para que no se vea tan robotico
            while(intentos < 4){//Intentamos las 4 direcciones como maximo, si no encuentra ninguna entonces se queda bloqueado hasta el siguiente movimiento
                bool puedeMover = false; // Verificamos si la nueva dirección esta bloqueada o no
                if(nuevaDir==0) puedeMover = !esMuro(f.y/30, f.x/30-1);
                else if(nuevaDir==1) puedeMover = !esMuro(f.y/30, f.x/30+1);
                else if(nuevaDir==2) puedeMover = !esMuro(f.y/30-1, f.x/30);
                else if(nuevaDir==3) puedeMover = !esMuro(f.y/30+1, f.x/30);
                if(puedeMover){ f.direccion = nuevaDir; break; }
                nuevaDir = (nuevaDir + 1) % 4;
                intentos++;
            }
        }

        if(f.direccion==0){ if(!esMuro(f.y/30, f.x/30-1)) f.x -= 30; }
        else if(f.direccion==1){ if(!esMuro(f.y/30, f.x/30+1)) f.x += 30; }
        else if(f.direccion==2){ if(!esMuro(f.y/30-1, f.x/30)) f.y -= 30; }
        else if(f.direccion==3){ if(!esMuro(f.y/30+1, f.x/30)) f.y += 30; }

        // Si Pac-Man toca al algun fantasma con el poder EL FANTASMA SE MUERE
        if((px/30) == (f.x/30) && (py/30) == (f.y/30)){
            al_draw_scaled_bitmap(explosion, 0, 0,
                                  al_get_bitmap_width(explosion),
                                  al_get_bitmap_height(explosion),
                                  f.x, f.y, 30, 30, 0);
            f.activo = false;
            f.respawnTime = al_get_time();
            al_play_sample(sonidoFantasma, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
        }
    } else {
        // Fantasma normal
        al_draw_scaled_bitmap(f.normal, 0, 0,
                              al_get_bitmap_width(f.normal),
                              al_get_bitmap_height(f.normal),
                              f.x, f.y, 30, 30, 0);

        // Movimiento del fantasma (cambia dirección si está bloqueado)
        bool bloqueado = false;
        if(f.direccion==0) bloqueado = esMuro(f.y/30, f.x/30-1);
        else if(f.direccion==1) bloqueado = esMuro(f.y/30, f.x/30+1);
        else if(f.direccion==2) bloqueado = esMuro(f.y/30-1, f.x/30);
        else if(f.direccion==3) bloqueado = esMuro(f.y/30+1, f.x/30);

        if(bloqueado){
            int intentos = 0; //Hacemos lo mismo que con los azulines
            int nuevaDir = rand() % 4;
            while(intentos < 4){
                bool puedeMover = false;
                if(nuevaDir==0) puedeMover = !esMuro(f.y/30, f.x/30-1);
                else if(nuevaDir==1) puedeMover = !esMuro(f.y/30, f.x/30+1);
                else if(nuevaDir==2) puedeMover = !esMuro(f.y/30-1, f.x/30);
                else if(nuevaDir==3) puedeMover = !esMuro(f.y/30+1, f.x/30);
                if(puedeMover){ f.direccion = nuevaDir; break; }
                nuevaDir = (nuevaDir + 1) % 4;
                intentos++;
            }
        }

        if(f.direccion==0){ if(!esMuro(f.y/30, f.x/30-1)) f.x -= 30; }
        else if(f.direccion==1){ if(!esMuro(f.y/30, f.x/30+1)) f.x += 30; }
        else if(f.direccion==2){ if(!esMuro(f.y/30-1, f.x/30)) f.y -= 30; }
        else if(f.direccion==3){ if(!esMuro(f.y/30+1, f.x/30)) f.y += 30; }

        // Si Pac-Man toca al fantasma se muere
        if((px/30) == (f.x/30) && (py/30) == (f.y/30)){
            salir = true;              // Se termina el ciclo principal
            derrotaPorFantasma = true; // Para mostrar el game over
        }
    }

    // Atajo del mapa
    if(f.x <= -30){ f.x = 540; }
    else if(f.x >= 570){ f.x = 0; }
}



/*Voy a tratar de simplificar el codigo, pero si va a estar dificil xd*/