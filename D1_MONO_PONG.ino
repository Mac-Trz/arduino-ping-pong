/**************************************************************************
  This is a library for several Adafruit displays based on ST77* drivers.

 **************************************************************************/

#include <Adafruit_GFX.h>    // Core graphics library
#include <Adafruit_ST7735.h> // Hardware-specific library for ST7735
#include <Adafruit_ST7789.h> // Hardware-specific library for ST7789
#include <SPI.h>

// For the breakout board, you can use any 2 or 3 pins.
// These pins will also work for the 1.8" TFT shield.
#define TFT_CS         D4
#define TFT_RST        -1 // Or set to -1 and connect to Arduino RESET pin
#define TFT_DC         D3


#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <math.h>

#define my_map_X_LEN 160
#define my_map_Y_LEN 80
#define PLATFORM_STEP 1
#define DEFAULT_WIDTH 15

#define UP_B 'o'
#define DOWN_B 'l'
#define UP_A 'w'
#define DOWN_A 's'
#define PLAYER_A_WON 1
#define PLAYER_B_WON 2
#define FRAME_TIME 200 //ms
#define BOUNCED 1
#define absolute(x) ((x)>0?(x):-(x))

#define BALL_INIT_SPEED_X 6
#define BALL_INIT_SPEED_Y 0.5
#define BALL_INIT_POS_X 10
#define BALL_INIT_POS_Y 0
#define BALL_RADIUS 2

//player input
#define PLAYER_B_UP D2
#define PLAYER_B_DOWN D1

enum input_t {QUIT,UP,DOWN,NOTHING};
enum manu_action_t {QUIT_MENU,START_GAME,OPTIONS,NOTHING_MENU};


struct platform{
    int x;
    int y;
    int width;
};
struct ball{
    float x;
    float y;
    float last_x;
    float last_y;
    float speed_x;
    float speed_y;
};

//void start_game();
//void options();
//void move_platform(int input,struct platform *pl_a,struct platform *pl_b);
//int move_ball(struct platform *pl_A, struct platform *pl_B, struct ball *bl, float time_diff);
//void draw(char my_map[my_map_Y_LEN][my_map_X_LEN]);
//void game_end(int ball_status);
//void update_my_map (struct platform *pl_A, struct platform *pl_B, struct ball *my_ball,char my_map[my_map_Y_LEN][my_map_X_LEN]);
//void calc_ball_speed(struct ball *my_ball,int left);


// OPTION 1 (recommended) is to use the HARDWARE SPI pins, which are unique
// to each board and not reassignable. For Arduino Uno: MOSI = pin 11 and
// SCLK = pin 13. This is the fastest mode of operation and is required if
// using the breakout board's microSD card.

// For 1.44" and 1.8" TFT with ST7735 use:
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// For 1.14", 1.3", 1.54", 1.69", and 2.0" TFT with ST7789:
//Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);


// OPTION 2 lets you interface the display using ANY TWO or THREE PINS,
// tradeoff being that performance is not as fast as hardware SPI above.
//#define TFT_MOSI D2  // Data out
//#define TFT_SCLK D1  // Clock out

// For ST7735-based displays, we will use this call
//Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);

// OR for the ST7789-based displays, we will use this call
//Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);


float p = 3.1415926;

void get_input(input_t *a, input_t *b);

manu_action_t get_menu_action(input_t a, input_t b);
void move_platform(input_t input_A,input_t input_B,struct platform *pl_A,struct platform *pl_B);
void draw(struct platform *pl_A, struct platform *pl_B, struct ball *my_ball);
void update_my_map (struct platform *pl_A, struct platform *pl_B, struct ball *my_ball,char my_map[my_map_Y_LEN][my_map_X_LEN]);
void calc_ball_speed(struct ball *my_ball,int left);
int move_ball(struct platform *pl_A, struct platform *pl_B, struct ball *my_ball, float time_diff);
void init_input();

float time_diff=(float)FRAME_TIME/(float)1000;
struct platform pl_A;
struct platform pl_B;
struct ball my_ball;

void setup(void) {
  Serial.begin(9600);
  Serial.print(F("Hello! ST77xx TFT Test"));
  init_input();
  tft.initR(INITR_MINI160x80_PLUGIN);  // Init ST7735S mini display

  tft.fillScreen(ST77XX_BLACK);
 
  delay(1000);
 
  char my_map [my_map_Y_LEN][my_map_X_LEN]={0};
  memset(my_map,' ',my_map_Y_LEN*my_map_X_LEN);

  my_ball.speed_x=BALL_INIT_SPEED_X;
  my_ball.speed_y=BALL_INIT_SPEED_Y;
  my_ball.x=BALL_INIT_POS_X;
  my_ball.y=BALL_INIT_POS_Y;
  my_ball.last_x=0;
  my_ball.last_y=0;
  
  pl_A.x=0;
  pl_A.y=my_map_Y_LEN/2;
  pl_A.width=DEFAULT_WIDTH;

  pl_B.x=my_map_X_LEN-1;
  pl_B.y=my_map_Y_LEN/2;
  pl_B.width=DEFAULT_WIDTH;

  //reset
  tft.fillScreen(ST77XX_BLACK);

}


void loop() {
    
    input_t input_A=NOTHING,input_B=NOTHING;
    int game_state=0;
 
    //update_my_map(&pl_A,&pl_B,&my_ball,my_map);
    get_input(&input_A,&input_B);
    move_platform(input_A,input_B,&pl_A,&pl_B);
    
    draw( &pl_A, &pl_B, &my_ball);

    //move ball, check winning cond
    game_state=move_ball(&pl_A,&pl_B,&my_ball,time_diff);
    if(game_state!=0) {
        game_end(game_state);
    }
    if(input_A!=QUIT && input_B!=QUIT);
   
    //delay(FRAME_TIME);
    yield();


   
}
void options() {
}

void game(){
   
}

void move_platform(input_t input_A, input_t input_B, struct platform *pl_A, struct platform *pl_B){

    if(input_A==UP){
        pl_A->y=pl_A->y -PLATFORM_STEP;
        if(pl_A->y < 1)pl_A->y=1;
    }
    if(input_A==DOWN){
        pl_A->y=pl_A->y+PLATFORM_STEP;
        if(pl_A->y>(my_map_Y_LEN-1-pl_A->width))pl_A->y=my_map_Y_LEN-1-pl_A->width;
    }
    if(input_B==UP){
        pl_B->y=pl_B->y -PLATFORM_STEP;
        if(pl_B->y < 1)pl_B->y=1;
    }
    if(input_B==DOWN){
        pl_B->y=pl_B->y+PLATFORM_STEP;
        if(pl_B->y>(my_map_Y_LEN-1-pl_B->width))pl_B->y=my_map_Y_LEN-1-pl_B->width;
    }
}



int move_ball(struct platform *pl_A, struct platform *pl_B, struct ball *my_ball, float time_diff){
    
    float y_diff=my_ball->speed_y*time_diff;
    float x_diff=my_ball->speed_x*time_diff;
    float border=0;
    float x=0,y=0,y_cross_point=0;

    float ball_next_x=my_ball->x+x_diff;
    float ball_next_y=my_ball->y+y_diff;
    int ball_status=0;

    my_ball->last_x=my_ball->x;
    my_ball->last_y=my_ball->y;

//    Serial.print("\nx=");
//    Serial.print(my_ball->x);
//    
//    Serial.print(" y=");
//    Serial.print(my_ball->y);
//    Serial.println("\nafter");
//    Serial.print("\nspeedx=");
//    Serial.print(my_ball->speed_x);
//    
//    Serial.print(" speed y=");
//    Serial.print(my_ball->speed_y);

  
    //check if ball bounces of platform or celling????
    if(y_diff>0){
        x=ball_next_x;
        y=ball_next_y;
    }
    else{
        x=my_ball->x;
        y=my_ball->y;
    }

    if( ball_next_x >my_map_X_LEN-1){
        Serial.println("here1");
     
        border=my_map_X_LEN-1;
        y_cross_point=absolute(y_diff);
        y_cross_point=absolute(border-x)/absolute(x_diff);
        y_cross_point=+y;
        if(y_diff==0){
            y_cross_point=my_ball->y;
        }
        if( (y_cross_point < ((float)pl_B->y+pl_B->width)) && (y_cross_point> pl_B->y)){
            //my_ball->x=-ball_next_x;
           
            calc_ball_speed(my_ball,1);
            y_diff=my_ball->speed_y*time_diff;
            x_diff=my_ball->speed_x*time_diff;
  
            my_ball->x=my_ball->x+x_diff;
            my_ball->y=my_ball->y+y_diff;
            Serial.println("here2");
     
            ball_status=BOUNCED;
        }
    }

    if( ball_next_x <1){
        Serial.println("here3");
     
        border=1;
        y_cross_point=absolute(y_diff)*absolute(border-x)/absolute(x_diff)+y;
        if(y_diff==0){
            y_cross_point=my_ball->y;
        }

        if( (y_cross_point < (pl_A->y+pl_A->width) ) && (y_cross_point > pl_A->y)){
            Serial.println("here4");
     
            //my_ball->x=-ball_next_x;
            calc_ball_speed(my_ball,0);
            y_diff=my_ball->speed_y*time_diff;
            x_diff=my_ball->speed_x*time_diff;
  
            my_ball->x=my_ball->x+x_diff;
            my_ball->y=my_ball->y+y_diff;
 
            ball_status=BOUNCED;
        }
    }

    //check celling
    if(ball_next_y<=1){
        Serial.println("here5");
        my_ball->y=-ball_next_y+1;
        my_ball->x=ball_next_x;
        my_ball->speed_y=-my_ball->speed_y;
        ball_status=BOUNCED;
    }
    //check bottom
    if(ball_next_y>my_map_Y_LEN-1){
        Serial.println("here6");
        Serial.print("\nx=");
        Serial.print(my_ball->x);
        
        Serial.print(" y=");
        Serial.print(my_ball->y);
//        my_ball->x=2*my_map_X_LEN-ball_next_x-1;
//        my_ball->y=ball_next_y;
//        my_ball->speed_x=-my_ball->speed_x;
        my_ball->y=2*my_map_Y_LEN-ball_next_y-1;
        my_ball->x=ball_next_x;
       
        my_ball->speed_y=-my_ball->speed_y;
        Serial.println("\nafter");
        Serial.print("\nx=");
        Serial.print(my_ball->x);
        
        Serial.print(" y=");
        Serial.print(my_ball->y);
        ball_status=BOUNCED;
    }

    //check if ball is past my_map sides
   

    if(ball_status!=BOUNCED){
        if(my_ball->x > my_map_X_LEN ){
            return PLAYER_A_WON;
        }
        if( my_ball->x < 0 ){
            return PLAYER_B_WON;
        }
       my_ball->x=ball_next_x;
       my_ball->y=ball_next_y;
    }
   
    return 0;

}

void calc_ball_speed(struct ball *my_ball,int left){
   // float my_speed=sqrt(my_ball->speed_x*my_ball->speed_x+my_ball->speed_y*my_ball->speed_y);
    if(left==1){
        
        // float rnd_x=(float)(rand() % (1000 + 1))/500;
        // float rnd_y=sqrt(1-rnd_x*rnd_x);
        // my_ball->speed_x=rnd_x*speed;
        // my_ball->speed_y=rnd_y*speed;
        my_ball->speed_x=-my_ball->speed_x;
        
    }
    else{
        // float rnd_x=(float)(rand() % (1000 + 1))/5001;
        // float rnd_y=sqrt(1-rnd_x*rnd_x);
        // my_ball->speed_x=rnd_x*speed;
        // my_ball->speed_y=rnd_y*speed;
        my_ball->speed_x=-my_ball->speed_x;
        
    }
}


void draw(struct platform *pl_A, struct platform *pl_B, struct ball *my_ball){
    
    //floor line      y  x    lenght         color
    tft.drawFastVLine(0, 0, tft.height()-1, ST77XX_WHITE);
    
    //celling line
    tft.drawFastVLine(tft.width()-1,0 , tft.height()-1, ST77XX_WHITE);

    //reset platform lines
    tft.drawFastHLine(0,pl_A->x,tft.width(), ST77XX_BLACK);
    tft.drawFastHLine(0,pl_B->x,tft.width(), ST77XX_BLACK);

    //reset ball
    tft.fillCircle(my_ball->last_y, my_ball->last_x, BALL_RADIUS, ST77XX_BLACK);
  
    //draw platforms line
    tft.drawFastHLine(pl_A->y,pl_A->x,pl_A->width, ST77XX_WHITE);
    tft.drawFastHLine(pl_B->y,pl_B->x, pl_B->width, ST77XX_WHITE);

    //draw ball
    tft.fillCircle(my_ball->y, my_ball->x, BALL_RADIUS, ST77XX_RED);
  
}

void game_end(int ball_status){
    if(ball_status==PLAYER_A_WON){
        tft.println("PLAYER A WON\n\r");
    }
    else if(ball_status==PLAYER_B_WON){
        tft.println("PLAYER B WON\n\r");
    }
    yield();
    delay(3000);
}

void get_input(input_t *a, input_t *b){
  if(digitalRead(PLAYER_B_UP)==1){
    *a=UP;
    *b=UP;
    
  }
  else if(digitalRead(PLAYER_B_DOWN)==1){
    
    *b=DOWN;
    *a=DOWN;
  }
  

}
void init_input(){
  pinMode(PLAYER_B_UP,INPUT);
  pinMode(PLAYER_B_DOWN,INPUT);
}
manu_action_t get_menu_action(input_t a, input_t b){
  
  return START_GAME;
}
       
void menu(manu_action_t){
  tft.println("Main Menu\n\r");
  tft.println("Start game.\n\r");
  tft.println("Options.\n\r");
  tft.println("Quit.\n\r");
}
