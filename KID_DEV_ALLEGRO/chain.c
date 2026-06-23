#include <stdio.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define NUM_ENEMIES 15
#define TIRO_INATIVO 0
#define TIRO_ATIVO 1
#define RAIO_TIRO 100
#define TEMPO_TIRO 2.0
#define BORDA_TIRO 4
#define SCORE_PENALTY 0.3

// Configuracoes principais da janela e do jogo.
const float FPS = 100;  

const int SCREEN_W = 639;
const int SCREEN_H = 479;
const int HERO_W = 30;
const int HERO_H = 40;



ALLEGRO_COLOR BKG_COLOR;
ALLEGRO_FONT *FONT_32;

typedef struct Tiro {
	// Representa um campo de forca: posicao, raio, tempo ativo e cor.
	int x, y;
	float raio;
	int modo;
	float timer;
	ALLEGRO_COLOR cor;
} Tiro;

typedef struct Ship {
	// Dados comuns para o jogador e para os inimigos.
	int x, y;
	int vel;	
	ALLEGRO_COLOR cor;
	Tiro tiro;
} Ship;

typedef struct Hero {

	// Nave controlada pelo jogador, direcao atual e pontuacao.
	Ship ship;
	int dir_x;
	int dir_y;
	float score;
} Hero;


typedef struct Enemy {

	// Inimigo circular. O campo ship.tiro vira a explosao quando ele morre.
	Ship ship;
	float raio;
	int active;


} Enemy;



void initTiro(Ship *s) {

	//printf("\nInit tiro!");

	// O campo de forca comeca pequeno, inativo e na posicao da nave.
	s->tiro.x = s->x;
	s->tiro.y = s->y;
	s->tiro.raio = 3;
	s->tiro.cor = s->cor;
	s->tiro.timer = TEMPO_TIRO;
	s->tiro.modo = TIRO_INATIVO;

}

void initGlobals() {
	// Inicializa cor de fundo e fonte usada nos textos.
	BKG_COLOR = al_map_rgb(10, 10, 10);
	//carrega o arquivo arial.ttf da fonte Arial e define que sera usado o tamanho 32 (segundo parametro)
	FONT_32 = al_load_font("arial.ttf", 32, 1);   
}




void initHero(Hero *s) {

	// Coloca o jogador na parte inferior da tela e zera a pontuacao.
	s->score = 0;
	s->ship.cor = al_map_rgb(100 + rand()%156, 100 + rand()%156, 100 + rand()%156);
	s->ship.x = SCREEN_W/2;
	s->ship.y = SCREEN_H - HERO_H - 10;
	s->ship.vel = 2;
	s->dir_x = 0;
	s->dir_y = 0;
	initTiro(&s->ship);

}

void drawScenario(Hero s) {

	char score_txt[5];

	// Limpa a tela a cada frame antes de desenhar tudo novamente.
	al_clear_to_color(BKG_COLOR);


}

void drawHero(Hero s) {


	// Desenha a nave do jogador como um triangulo.
	al_draw_filled_triangle(s.ship.x, s.ship.y, s.ship.x - HERO_W/2, s.ship.y + HERO_H, s.ship.x + HERO_W/2, s.ship.y + HERO_H, s.ship.cor);

	char score_txt[5];
	sprintf(score_txt, "%d", (int)s.score);
	//imprime o texto armazenado em my_text na posicao x=10,y=10 e com a cor rgb(128,200,30)
	al_draw_text(FONT_32, s.ship.cor, 100, 20, 0, score_txt);	

	// Desenha o campo de forca do jogador quando ele estiver ativo.
	al_draw_circle(s.ship.tiro.x, s.ship.tiro.y, s.ship.tiro.raio, s.ship.tiro.cor, BORDA_TIRO);


}

void chain_init_enemy(Enemy *e) {
	// Cria/reinicia um inimigo com tamanho, velocidade, cor e posicao aleatorios.
    e->active = 1;
    e->raio = rand() % 30 + 11;
    e->ship.vel = rand() % 4 + 1;
    e->ship.x = e->raio + rand() % (SCREEN_W - 2 * (int)e->raio);
    e->ship.y = -(e->raio + rand() % 500);
    e->ship.cor = al_map_rgb(rand()%256, rand()%256, rand()%256);
    initTiro(&e->ship);
}


void chain_draw_enemies(Enemy enemies[]) {
	// Desenha inimigos vivos e tambem os campos de forca dos inimigos mortos.
    int i;
    for(i = 0; i < NUM_ENEMIES; i++) {
        if(enemies[i].active) {
            al_draw_filled_circle(
                enemies[i].ship.x,
                enemies[i].ship.y,
                enemies[i].raio,
                enemies[i].ship.cor
            );
        }

		if(enemies[i].ship.tiro.modo == TIRO_ATIVO) {
			al_draw_circle(
				enemies[i].ship.tiro.x,
				enemies[i].ship.tiro.y,
				enemies[i].ship.tiro.raio,
				enemies[i].ship.tiro.cor,
				2
			);
		}
    }
}



void updateHero(Hero *s) {

	// Atualiza a posicao do jogador de acordo com as teclas pressionadas.
	s->ship.x += s->dir_x * s->ship.vel;

	s->ship.y += s->dir_y * s->ship.vel;

	if(s->ship.x < HERO_W/2)
		s->ship.x = HERO_W/2;
	if(s->ship.x > SCREEN_W - HERO_W/2)
		s->ship.x = SCREEN_W - HERO_W/2;

	if(s->ship.y < 0)
		s->ship.y = 0;
	if(s->ship.y > SCREEN_H - HERO_H)
		s->ship.y = SCREEN_H - HERO_H;

	// Se o campo de forca esta inativo, ele acompanha a nave.
	// Se esta ativo, apenas o temporizador dele diminui.
	if(s->ship.tiro.modo != TIRO_ATIVO) {
		s->ship.tiro.x = s->ship.x;
		s->ship.tiro.y = s->ship.y;
	}
	else {
		if(s->ship.tiro.timer > 0)
			s->ship.tiro.timer -= 1.0/FPS;
		else
			initTiro(&s->ship);
	}

}

void chain_update_enemies(Enemy enemies[]) {
	// Move os inimigos para baixo e controla o tempo das explosoes deles.
    int i;
    for(i = 0; i < NUM_ENEMIES; i++) {
        if(enemies[i].active) {
            enemies[i].ship.y += enemies[i].ship.vel;
            if(enemies[i].ship.y > SCREEN_H + enemies[i].raio)
                chain_init_enemy(&enemies[i]);
        }

        if(enemies[i].ship.tiro.modo == TIRO_ATIVO) {
            if(enemies[i].ship.tiro.timer > 0)
                enemies[i].ship.tiro.timer -= 1.0/FPS;
            else {
                initTiro(&enemies[i].ship);
                // se inimigo está morto e campo expirou, reinicia ele
                if(!enemies[i].active)
                    chain_init_enemy(&enemies[i]);
            }
        }
    }
}

int chain_hero_collision(Hero h,Enemy enemies[]){

	// Verifica colisao direta entre o jogador e qualquer inimigo vivo.
	int i;
	float dx,dy,dist;

	for(i = 0;i < NUM_ENEMIES;i++){

		if(enemies[i].active){
			
			dx = enemies[i].ship.x - h.ship.x;
			dy = enemies[i].ship.y - h.ship.y;
			dist = sqrt(dx*dx + dy*dy);
		
		if(dist < enemies[i].raio + HERO_W/2)	
			return 1;
		}
	}
	return 0;
}


void chain_force_field_collision(Hero *h, Enemy enemies[]) {
	// Verifica se o campo de forca do jogador destruiu algum inimigo.
    int i;
    float dx, dy, dist;

    if(h->ship.tiro.modo != TIRO_ATIVO)
        return;

    for(i = 0; i < NUM_ENEMIES; i++) {
        if(enemies[i].active) {
            dx = enemies[i].ship.x - h->ship.tiro.x;
            dy = enemies[i].ship.y - h->ship.tiro.y;
            dist = sqrt(dx*dx + dy*dy);

            if(dist < enemies[i].raio + h->ship.tiro.raio){
				// O inimigo morre, soma pontos e cria sua propria explosao.
                enemies[i].active = 0;
				h->score += enemies[i].raio;
				enemies[i].ship.tiro.x = enemies[i].ship.x;
				enemies[i].ship.tiro.y = enemies[i].ship.y;
				enemies[i].ship.tiro.modo = TIRO_ATIVO;
				enemies[i].ship.tiro.raio = enemies[i].raio;
				enemies[i].ship.tiro.timer = TEMPO_TIRO;
			}
        }
    }
}
void chain_reaction(Enemy enemies[], Hero *h){

	// Verifica se a explosao de um inimigo destruiu outros inimigos.
	int i,j;
	float dx,dy,dist;

	for(i=0;i<NUM_ENEMIES;i++){
		if(enemies[i].ship.tiro.modo == TIRO_ATIVO){
			for(j=0;j<NUM_ENEMIES;j++){
				if(enemies[j].active){

					dx = enemies[j].ship.x - enemies[i].ship.tiro.x;
					dy = enemies[j].ship.y - enemies[i].ship.tiro.y;
					dist = sqrt(dx*dx + dy*dy);

					if(dist < enemies[j].raio + enemies[i].ship.tiro.raio){
						// Cada inimigo destruido tambem gera outro campo de forca.
						enemies[j].active = 0;
						h->score += enemies[j].raio;
						enemies[j].ship.tiro.x = enemies[j].ship.x;
						enemies[j].ship.tiro.y = enemies[j].ship.y;
						enemies[j].ship.tiro.modo = TIRO_ATIVO;
						enemies[j].ship.tiro.raio = enemies[j].raio;
						enemies[j].ship.tiro.timer = TEMPO_TIRO;
					
				}
			}
		}
	}
}
}

float chain_load_record() {
	// Le o recorde salvo no arquivo. Se o arquivo nao existir, o recorde comeca em 0.
	float record = 0;
	FILE *f = fopen("record.txt", "r");
	if(f != NULL) {
		fscanf(f, "%f", &record);
		fclose(f);
	}
	return record;
}

void chain_save_record(float score) {
	// Salva a pontuacao apenas se ela for maior que o recorde antigo.
	float record = chain_load_record();
	if(score > record) {
		FILE *f = fopen("record.txt", "w");
		if(f != NULL) {
			fprintf(f, "%f", score);
			fclose(f);
		}
	}
}



int main(int argc, char **argv){

	// Usa o horario atual como semente para os valores aleatorios.
	srand(time(NULL));

	int i;
	
	ALLEGRO_DISPLAY *display = NULL;
	ALLEGRO_EVENT_QUEUE *event_queue = NULL;
	ALLEGRO_TIMER *timer = NULL;
   
	//----------------------- rotinas de inicializacao ---------------------------------------
    
	//inicializa o Allegro
	if(!al_init()) {
		fprintf(stderr, "failed to initialize allegro!\n");
		return -1;
	}
	
    //inicializa o módulo de primitivas do Allegro
    if(!al_init_primitives_addon()){
		fprintf(stderr, "failed to initialize primitives!\n");
        return -1;
    }	
	
   
	//cria um temporizador que incrementa uma unidade a cada 1.0/FPS segundos
    timer = al_create_timer(1.0 / FPS);
    if(!timer) {
		fprintf(stderr, "failed to create timer!\n");
		return -1;
	}
 
	//cria uma tela com dimensoes de SCREEN_W, SCREEN_H pixels
	display = al_create_display(SCREEN_W, SCREEN_H);
	if(!display) {
		fprintf(stderr, "failed to create display!\n");
		al_destroy_timer(timer);
		return -1;
	}

	//instala o teclado
	if(!al_install_keyboard()) {
		fprintf(stderr, "failed to install keyboard!\n");
		return -1;
	}

	//inicializa o modulo allegro que carrega as fontes
	al_init_font_addon();

	//inicializa o modulo allegro que entende arquivos tff de fontes
	if(!al_init_ttf_addon()) {
		fprintf(stderr, "failed to load tff font module!\n");
		return -1;
	}
	
	//carrega o arquivo arial.ttf da fonte Arial e define que sera usado o tamanho 32 (segundo parametro)
    ALLEGRO_FONT *size_32 = al_load_font("arial.ttf", 32, 1);   
	if(size_32 == NULL) {
		fprintf(stderr, "font file does not exist or cannot be accessed!\n");
	}

 	//cria a fila de eventos
	event_queue = al_create_event_queue();
	if(!event_queue) {
		fprintf(stderr, "failed to create event_queue!\n");
		al_destroy_display(display);
		return -1;
	}
   


	//registra na fila os eventos de tela (ex: clicar no X na janela)
	al_register_event_source(event_queue, al_get_display_event_source(display));
	//registra na fila os eventos de tempo: quando o tempo altera de t para t+1
	al_register_event_source(event_queue, al_get_timer_event_source(timer));
	//registra na fila os eventos de teclado (ex: pressionar uma tecla)
	al_register_event_source(event_queue, al_get_keyboard_event_source());


	//----------------------jogo-------------------

	//inicializa globais
	initGlobals();

	//Cria o heroi
	Hero Hero;
	initHero(&Hero);


	//cria os inimigos:
	Enemy enemies[NUM_ENEMIES];
	// Inicializa todos os inimigos antes do loop principal.
	for(i=0; i<NUM_ENEMIES;i++){
		chain_init_enemy(&enemies[i]);
	}
	


	//inicia o temporizador
	al_start_timer(timer);
	
	int playing = 1;
	while(playing) {
		ALLEGRO_EVENT ev;
		//espera por um evento e o armazena na variavel de evento ev
		al_wait_for_event(event_queue, &ev);

		//se o tipo de evento for um evento do temporizador, ou seja, se o tempo passou de t para t+1
		if(ev.type == ALLEGRO_EVENT_TIMER) {


			// Ordem do frame: limpa, atualiza, verifica colisoes, desenha e mostra.
			drawScenario(Hero);
			chain_update_enemies(enemies);
			updateHero(&Hero);
			// Penalidade de tempo: a pontuacao diminui um pouco a cada frame.
			Hero.score -= SCORE_PENALTY;
			chain_force_field_collision(&Hero, enemies);
			chain_reaction(enemies, &Hero);

			if(chain_hero_collision(Hero, enemies))
				playing = 0;

			chain_draw_enemies(enemies);
			drawHero(Hero);

			//atualiza a tela (quando houver algo para mostrar)
			al_flip_display();


			//pausa o jogo por x segundos se o jogador morrer
			if(!playing)
				al_rest(1);

		}
		//se o tipo de evento for o fechamento da tela (clique no x da janela)
		else if(ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
			playing = 0;
		}
		//se o tipo de evento for um pressionar de uma tecla
		else if(ev.type == ALLEGRO_EVENT_KEY_DOWN) {
			//imprime qual tecla foi
			//printf("\ncodigo tecla: %d", ev.keyboard.keycode);

			switch(ev.keyboard.keycode) {
			//se a tecla for o W
				case ALLEGRO_KEY_W:
					Hero.dir_y--;
				break;

				case ALLEGRO_KEY_S:
					Hero.dir_y++;
				break;

				case ALLEGRO_KEY_A:
					Hero.dir_x--;
				break;

				case ALLEGRO_KEY_D:
					Hero.dir_x++;
				break;	

				case ALLEGRO_KEY_SPACE:
					if(Hero.ship.tiro.modo == TIRO_INATIVO) {
						Hero.ship.tiro.modo = TIRO_ATIVO;
						Hero.ship.tiro.raio = RAIO_TIRO;
					}
				break;
			}
		}			

		else if(ev.type == ALLEGRO_EVENT_KEY_UP) {
			//imprime qual tecla foi
			//printf("\ncodigo tecla: %d", ev.keyboard.keycode);

			switch(ev.keyboard.keycode) {
			//se a tecla for o W
				case ALLEGRO_KEY_W:
					Hero.dir_y++;
				break;

				case ALLEGRO_KEY_S:
					Hero.dir_y--;
				break;

				case ALLEGRO_KEY_A:
					Hero.dir_x++;
				break;

				case ALLEGRO_KEY_D:
					Hero.dir_x--;
				break;	
				/*
				case ALLEGRO_KEY_SPACE:
					if(Hero.tiro.modo == TIRO_HOLDING)
						Hero.tiro.modo = TIRO_ATIVO;
				break;		
				*/		
			}			

		}

	} //fim do while
     
	//procedimentos de fim de jogo (fecha a tela, limpa a memoria, etc)
	// Mostra pontuacao final, recorde antigo e mensagem se houve novo recorde.
	float record = chain_load_record();
	chain_save_record(Hero.score);
	

		char my_text[100];
		al_clear_to_color(al_map_rgb(0,0,0));
	 	sprintf(my_text, "Pontuação: %d", (int)Hero.score);
		al_draw_text(FONT_32, al_map_rgb(220, 30, 0), SCREEN_W/3, SCREEN_H/2, 0, my_text);

		sprintf(my_text, "Recorde: %d", (int)record);
		al_draw_text(FONT_32, al_map_rgb(30, 200, 220), SCREEN_W/3, SCREEN_H/2 + 50, 0, my_text);

		if(Hero.score > record) {
			al_draw_text(FONT_32, al_map_rgb(255, 215, 0), SCREEN_W/3, SCREEN_H/2 + 100, 0, "Novo recorde!");
		}


		al_flip_display();
		al_rest(3);	
 
	al_destroy_timer(timer);
	al_destroy_display(display);
	al_destroy_event_queue(event_queue);
   
 
	return 0;
}
