#include <amthanh.h>
#include <iostream>
using namespace std;
Mix_Music* nhacnen = nullptr;


bool khoitao(){
    if(Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048)<0){
        cout << "Lỗi"<< Mix_GetError()<<endl;
        return false;
    }
    return true;

}
void phatnhac(const char* duongdan){
    nhacnen = Mix_LoadMUS(duongdan);
    if(!nhacnen){
        cout << "Không tải được âm thanh"<< Mix_GetError()<<endl;
    }
    if(Mix_PlayMusic(nhacnen, -1)==-1){
        cout << "Không thể phát nhạc"<< Mix_GetError()<<endl;
    }
}

void dungnhac(){
    if(nhacnen){
        Mix_FreeMusic(nhacnen);
        nhacnen= nullptr;
    }
    Mix_HaltMusic();
    Mix_CloseAudio();
}