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

const float FPS = 100;  

const int SCREEN_W = 639;
const int SCREEN_H = 479;
const int HERO_W = 30;
const int HERO_H = 40;



ALLEGRO_COLOR BKG_COLOR;
ALLEGRO_FONT *FONT_32;

typedef struct Tiro {
	int x, y;
	float raio;
	int modo;
	float timer;
	ALLEGRO_COLOR cor;
} Tiro;

typedef struct Ship {
	int x, y;
	int vel;	
	ALLEGRO_COLOR cor;
	Tiro tiro;
} Ship;

typedef struct Hero {

	Ship ship;
	int dir_x;
	int dir_y;
	float score;
} Hero;


typedef struct Enemy {

	Ship ship;
	float raio;
	int active;

} Enemy;



void initTiro(Ship *s) {

	s->tiro.x = s->x;
	s->tiro.y = s->y;
	s->tiro.raio = 3;
	s->tiro.cor = s->cor;
	s->tiro.timer = TEMPO_TIRO;
	s->tiro.modo = TIRO_INATIVO;

}

void initGlobals() {
	BKG_COLOR = al_map_rgb(10, 10, 10);
	FONT_32 = al_load_font("arial.ttf", 32, 1);   
}




void initHero(Hero *s) {

	s->score = 0;
	s->ship.cor = al_map_rgb(100 + rand()%156, 100 + rand()%156, 100 + rand()%156);
	s->ship.x = SCREEN_W/2;
	s->ship.y = SCREEN_H - HERO_H - 10;
	s->ship.vel = 5;
	s->dir_x = 0;
	s->dir_y = 0;
	initTiro(&s->ship);

}

void drawScenario(Hero s) {

	char score_txt[20];

	al_clear_to_color(BKG_COLOR);


}

void drawHero(Hero s) {


	al_draw_filled_triangle(s.ship.x, s.ship.y, s.ship.x - HERO_W/2, s.ship.y + HERO_H, s.ship.x + HERO_W/2, s.ship.y + HERO_H, s.ship.cor);

	al_draw_textf(FONT_32, s.ship.cor, SCREEN_W - 10, SCREEN_H - 40,
		ALLEGRO_ALIGN_RIGHT, "%d", (int)s.score);

	al_draw_circle(s.ship.tiro.x, s.ship.tiro.y, s.ship.tiro.raio, s.ship.tiro.cor, BORDA_TIRO);

}

void chain_init_enemy(Enemy *e) {
    e->active = 1;
	e->raio = rand() % 30 + 11;
	e->ship.vel = rand() % 4 + 1;
	e->ship.cor = al_map_rgb(rand()%256, rand()%256, rand()%256);
    e->ship.x = e->raio + rand() % (SCREEN_W - 2 * (int)e->raio);
    e->ship.y = -(e->raio + rand() % 500);
    initTiro(&e->ship);
}


void chain_draw_enemies(Enemy enemies[]) {
    int i;
    for(i = 0; i < NUM_ENEMIES; i++) {
        if(enemies[i].active) {
            al_draw_filled_circle(
                enemies[i].ship.x,enemies[i].ship.y,enemies[i].raio,enemies[i].ship.cor);
		}
		if(enemies[i].ship.tiro.modo == TIRO_ATIVO) {
			al_draw_circle(enemies[i].ship.tiro.x,enemies[i].ship.tiro.y,enemies[i].ship.tiro.raio,enemies[i].ship.tiro.cor,2);
		}
    }
}



void updateHero(Hero *s) {

	s->ship.x += s->dir_x * 2;

	s->ship.y += s->dir_y * s->ship.vel;

	if(s->ship.x < HERO_W/2)
		s->ship.x = HERO_W/2;
	if(s->ship.x > SCREEN_W - HERO_W/2)
		s->ship.x = SCREEN_W - HERO_W/2;

	if(s->ship.y < 0)
		s->ship.y = 0;
	if(s->ship.y > SCREEN_H - HERO_H)
		s->ship.y = SCREEN_H - HERO_H;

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
                if(!enemies[i].active)
                    chain_init_enemy(&enemies[i]);
            }
        }
    }
}

int chain_hero_collision(Hero h,Enemy enemies[]){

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
				enemies[i].active = 0;
				enemies[i].ship.tiro.x = enemies[i].ship.x;
				enemies[i].ship.tiro.y = enemies[i].ship.y;
				enemies[i].ship.tiro.modo = TIRO_ATIVO;
				
				enemies[i].ship.tiro.timer = TEMPO_TIRO;
				enemies[i].ship.tiro.raio = enemies[i].raio;
				
				h->score += enemies[i].raio;
			}
        }
    }
}
void chain_reaction(Enemy enemies[], Hero *h){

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
						enemies[j].active = 0;
						enemies[j].ship.tiro.x = enemies[j].ship.x;
						enemies[j].ship.tiro.y = enemies[j].ship.y;
						enemies[j].ship.tiro.modo = TIRO_ATIVO;
						enemies[j].ship.tiro.timer = TEMPO_TIRO;
						enemies[j].ship.tiro.raio = enemies[j].raio;
    					h->score += enemies[j].raio;
				}
			}
		}
	}
}
}

float chain_load_record() {
	float record = 0;
	FILE *f = fopen("record.txt", "r");
	if(f != NULL) {
		fscanf(f, "%f", &record);
		fclose(f);
	}
	return record;
}

void chain_save_record(float score) {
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

	srand(time(NULL));

	int i;
	
	ALLEGRO_DISPLAY *display = NULL;
	ALLEGRO_EVENT_QUEUE *event_queue = NULL;
	ALLEGRO_TIMER *timer = NULL;
   
    
	if(!al_init()) {
		fprintf(stderr, "failed to initialize allegro!\n");
		return -1;
	}
	
    if(!al_init_primitives_addon()){
		fprintf(stderr, "failed to initialize primitives!\n");
        return -1;
    }	
	
   
    timer = al_create_timer(1.0 / FPS);
    if(!timer) {
		fprintf(stderr, "failed to create timer!\n");
		return -1;
	}
 
	display = al_create_display(SCREEN_W, SCREEN_H);
	if(!display) {
		fprintf(stderr, "failed to create display!\n");
		al_destroy_timer(timer);
		return -1;
	}

	if(!al_install_keyboard()) {
		fprintf(stderr, "failed to install keyboard!\n");
		return -1;
	}

	al_init_font_addon();

	if(!al_init_ttf_addon()) {
		fprintf(stderr, "failed to load tff font module!\n");
		return -1;
	}
	
    ALLEGRO_FONT *size_32 = al_load_font("arial.ttf", 32, 1);   
	if(size_32 == NULL) {
		fprintf(stderr, "font file does not exist or cannot be accessed!\n");
	}

	event_queue = al_create_event_queue();
	if(!event_queue) {
		fprintf(stderr, "failed to create event_queue!\n");
		al_destroy_display(display);
		return -1;
	}
   
	al_register_event_source(event_queue, al_get_display_event_source(display));
	al_register_event_source(event_queue, al_get_timer_event_source(timer));
	al_register_event_source(event_queue, al_get_keyboard_event_source());


	initGlobals();

	Hero Hero;
	initHero(&Hero);


	Enemy enemies[NUM_ENEMIES];
	for(i=0; i<NUM_ENEMIES;i++){
		chain_init_enemy(&enemies[i]);
	}
	


	al_start_timer(timer);
	
	int playing = 1;
	while(playing) {
		ALLEGRO_EVENT ev;
		al_wait_for_event(event_queue, &ev);

		if(ev.type == ALLEGRO_EVENT_TIMER) {


			drawScenario(Hero);
			chain_update_enemies(enemies);
			updateHero(&Hero);
			Hero.score -= SCORE_PENALTY;
			chain_force_field_collision(&Hero, enemies);
			chain_reaction(enemies, &Hero);

			if(chain_hero_collision(Hero, enemies))
				playing = 0;

			chain_draw_enemies(enemies);
			drawHero(Hero);

			al_flip_display();


			if(!playing)
				al_rest(1);

		}
		else if(ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
			playing = 0;
		}
		else if(ev.type == ALLEGRO_EVENT_KEY_DOWN) {

			switch(ev.keyboard.keycode) {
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

			switch(ev.keyboard.keycode) {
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
			}			

		}

	}
     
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
