#include <SDL.h>
#include <SDL_image.h>
#include <stdbool.h>
#include "navigation.h"
static void input(int action,int *focus,bool *opened){
 if(action==5){*opened=false;return;}
 if(action==4){*opened=true;return;}
 if(!*opened && action>=0 && action<4)*focus=nav_move(*focus,action);
}
int main(void){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0)return 1;
 if(!(IMG_Init(IMG_INIT_PNG)&IMG_INIT_PNG)){SDL_Quit();return 1;}
 SDL_Window *w=SDL_CreateWindow("bawertL V0.4.4 UI preview",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1080,680,SDL_WINDOW_RESIZABLE);
 SDL_Renderer *r=w?SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE):NULL;
 SDL_Texture *t=r?IMG_LoadTexture(r,"menu.png"):NULL;
 if(!t){if(r)SDL_DestroyRenderer(r);if(w)SDL_DestroyWindow(w);IMG_Quit();SDL_Quit();return 1;}
 SDL_RenderSetLogicalSize(r,1080,680); SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
 SDL_GameController *pad=NULL;
 for(int i=0;i<SDL_NumJoysticks()&&!pad;i++)if(SDL_IsGameController(i))pad=SDL_GameControllerOpen(i);
 int focus=2;bool opened=false,run=true;
 while(run){SDL_Event e;while(SDL_PollEvent(&e)){
 int a=-1;
 if(e.type==SDL_QUIT)run=false;
 if(e.type==SDL_CONTROLLERDEVICEADDED&&!pad&&SDL_IsGameController(e.cdevice.which))pad=SDL_GameControllerOpen(e.cdevice.which);
 if(e.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))==e.cdevice.which){SDL_GameControllerClose(pad);pad=NULL;}
 if(e.type==SDL_KEYDOWN&&!e.key.repeat){switch(e.key.keysym.sym){case SDLK_UP:a=0;break;case SDLK_DOWN:a=1;break;case SDLK_LEFT:a=2;break;case SDLK_RIGHT:a=3;break;case SDLK_RETURN:a=4;break;case SDLK_ESCAPE:a=5;break;default:break;}}
 if(e.type==SDL_CONTROLLERBUTTONDOWN){switch(e.cbutton.button){case SDL_CONTROLLER_BUTTON_DPAD_UP:a=0;break;case SDL_CONTROLLER_BUTTON_DPAD_DOWN:a=1;break;case SDL_CONTROLLER_BUTTON_DPAD_LEFT:a=2;break;case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:a=3;break;case SDL_CONTROLLER_BUTTON_A:a=4;break;case SDL_CONTROLLER_BUTTON_B:a=5;break;default:break;}}
 input(a,&focus,&opened);
 }
 SDL_RenderClear(r);SDL_RenderCopy(r,t,NULL,NULL);NavRect n=nav_rect[focus];SDL_SetRenderDrawColor(r,255,215,100,255);
 for(int i=0;i<3;i++){SDL_Rect b={n.x+i,n.y+i,n.w-2*i,n.h-2*i};SDL_RenderDrawRect(r,&b);}
 if(opened){SDL_Rect b={n.x+4,n.y+4,n.w-8,n.h-8};SDL_SetRenderDrawColor(r,255,215,100,75);SDL_RenderFillRect(r,&b);}
 SDL_SetWindowTitle(w,opened?"bawertL V0.4.4 | Selected (Circle / Escape to return)":"bawertL V0.4.4 | Navigation preview");SDL_RenderPresent(r);SDL_Delay(16);
 }
 if(pad){SDL_GameControllerClose(pad);}
 SDL_DestroyTexture(t);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);IMG_Quit();SDL_Quit();return 0;
}
