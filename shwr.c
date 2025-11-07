// PRO TIP: if you are running this in dwm, or in any other wm that is tiling by default, add a filter/mask/whatev to make sure it starts floating :3

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <X11/Xutil.h>
#include <X11/Xlib.h>
#include <time.h>

#include <X11/Xft/Xft.h>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>


#define WIDTH 0x200
#define HEIGT 0x100
#define TIMER 0x4
#define CORNR 3 //0 - Top Left, 1 - Top Right, 2 - Bottom Left, 3 - Bottom Right
#define SFONT "Unifont:size=20" // default - monospace
#define BFONT "Unifont:size=50" // default - monospace

#define BCOLR {65535, 55552,     0, 65535} //color of the time, 0-65535
#define DCOLR {60000, 50000,     0, 65535} //color of the date
#define SCOLR {65535, 55552, 62976, 65535} //color of everything else
#define ICOLR {65535, 22271, 54271, 65535} //color of the focuseditem
//ff57d4
#define FCOLR {65535,  7680,  7680, 11776} //color of the background (goes ARGB for some reason)
#define VCOLR {65535,  8000, 12000,  8000} //color of the VPNbg (goes ARGB for some reason)
#define LCOLR {65535, 65535, 55552, 62976} //color of slider
#define KCOLR {65535, 65535, 22271, 54271} //color of the knob

#define BUFFR 0x200

enum {
        RECT_X = 00,
        RECT_Y = 00,
        RECT_WIDTH  = WIDTH,
        RECT_HEIGHT = HEIGT,

        WIN_WIDTH  = WIDTH,
        WIN_HEIGHT = HEIGT,
        WIN_BORDER = 1
};

char *BrighText, *BatteryText, *VolumeText, *MicText, *TimeText, *DateText, *SCTimeText, *PingText, *LipText, *PipText;
int isVPN, isFocused = 0, isInteracted = 0, isPressed = 0, isHold = 0, isIP = 0, SliderValue = 0, OldSliderValue = 0;
int BrightnessQ = 0, BatteryQ = 0, VolumeQ = 0, MicQ = 0, isMute = 0, isDeaf = 0;

enum PossibleModes { Basic, Brightness, Battery, Volume, Mic, IP, SCCalendar, SICalendar};

void getIPs(){
    FILE * fp;
    char temp[BUFFR];

    { //{{{ Local IP
        memset(temp, 0, BUFFR);
        memset(LipText, 0, BUFFR);
        int s=socket(2,2,0);
        struct sockaddr_in a={2,htons(1)};
        inet_pton(2,"192.168.0.1",&a.sin_addr);
        connect(s,(void*)&a,16);
        getsockname(s,(void*)&a,(int[]){16});
        strcpy(LipText, inet_ntoa(a.sin_addr));
	close(s);
    } //}}}
    { //{{{ Public IP

        memset(PipText, 0, BUFFR);

        FILE *fp = popen("curl -s she-a.eu/get-ip", "r");
        if (!fp) {
            perror("popen failed");
        }

        // get the output
        fread(PipText, 1, BUFFR-1, fp);
        pclose(fp);
    } //}}}
}

void topText(){ //{{{where it gets all the data
    FILE * fp;
    char temp[BUFFR];
    //define BrighText to empty


    { //{{{ Brightness
        BrightnessQ = 0;
        //path definition
        memset(temp, 0, BUFFR);
        memset(BrighText, 0, BUFFR);
        char path[BUFFR] = "/sys/class/backlight/amdgpu_bl1/brightness";

        fp = fopen(path,"r");
        if(!fp){
			path[30] = '0';
			fp = fopen(path, "r");
			if(!fp){
    	        fprintf(stderr, "Cannot open brightness file\n");
	            exit(1);}
        }
        fgets(temp, BUFFR, fp);
        // {{{
        strcpy(BrighText, temp);
        if(BrighText[strlen(BrighText) - 1] == '\n')
            BrighText[strlen(BrighText) - 1] = 0;
        strcat(BrighText, "B");
        // }}}
        
        fclose(fp); 
        int p = 0;
        while(temp[p] && temp[p] != '\n')
            BrightnessQ = BrightnessQ * 10 + temp[p++] - '0';
        BrightnessQ /= 2.55;
    } //}}}
    { //{{{ PING
        char ch[2];
        int i=0;
        memset(temp, 0, BUFFR);
        memset(PingText, 0, BUFFR);
        FILE *fp = popen("ping -c 1 she-a.eu", "r");

        if (fp == NULL) {
            perror("popen failed");
        }

        while (fgets(ch, 2, fp) != NULL) {
                temp[i++] = ch[0];
        }
        if(strstr(temp, "time=") != NULL){
            strncpy(temp, strstr(temp, "time")+5, BUFFR);
            *(strchr(temp, '\n')-3) = 0;
        }
        else strncpy(temp, "NO", 3);
        strcpy(PingText, temp);
        if(strstr(temp, "NO") == NULL)
            PingText[strlen(PingText)-2] = 0;
        strcat(PingText, "P");
        if(fp)
            pclose(fp);
    } //}}}
    { //{{{ Battery

        memset(temp, 0, BUFFR);
        memset(BatteryText, 0, BUFFR);
        char* path = "/sys/class/power_supply/BAT0/capacity";

        fp = fopen(path,"r");
        if(!fp){
            fprintf(stderr, "Cannot open battery file\n");
            exit(1);
        }
        fgets(temp, BUFFR, fp);
        strcpy(BatteryText, temp);
        if(BatteryText[strlen(BatteryText) - 1]== '\n')
            BatteryText[strlen(BatteryText) - 1] = 0;
        fclose(fp);
        int p = 0;
        BatteryQ = 0;
        while(temp[p] && temp[p] != '\n')
            BatteryQ = BatteryQ * 10 + temp[p++] - '0';
//        printf("%i, %s", BatteryQ, temp);  
        
        fp = fopen("/sys/class/power_supply/BAT0/status","r");
        if(!fp){
            fprintf(stderr, "Cannot open battery file\n");
            exit(1);
        }
        fgets(temp, BUFFR, fp);
        if(temp[0] == 'D')
            strcat(BatteryText,"-");
        else if(temp[0] == 'C')
            strcat(BatteryText,"+");
        else
            strcat(BatteryText,"?");
        BatteryText[3] = ' ';
        BatteryText[4] = '\0';
        fclose(fp);
    } //}}}
    { //{{{Volume

        memset(temp, 0, BUFFR);
        memset(VolumeText, 0, BUFFR);
        { //{{{ Actual volume part

            fp = popen("pamixer --get-volume", "r");
            if(!fp){
                fprintf(stderr, "Cannot open volume function\n");
//                exit(1);
            }
            char reading[BUFFR];
            while (fgets(reading, BUFFR, fp) != NULL); 
            strcpy(VolumeText, reading);
            if(VolumeText[strlen(VolumeText) - 1] == '\n')
                VolumeText[strlen(VolumeText) - 1] = 0;
            int p = 0;
            VolumeQ = 0;
            while(reading[p] && reading[p] != '\n')
                VolumeQ = VolumeQ * 10 + reading[p++] - '0';
        } 
            pclose(fp);

        //}}}
        { //{{{ Get muted part
            memset(temp, 0, BUFFR);
            fp = popen("pamixer --get-mute", "r");
            if(!fp){
                fprintf(stderr, "Cannot open volume function\n");
//                exit(1);
            }
            char reading[2];
            while (fgets(reading, sizeof(reading), fp) != NULL) {
               temp[strlen(temp)] = reading[0]; 
            }
            if(temp[0] == 't'){
                strcat(VolumeText, "#"); isDeaf = 1;}
            else if(temp[0] == 'f'){
                strcat(VolumeText, "="); isDeaf = 0;}
            else
                strcat(VolumeText, "?");
        } 
        pclose(fp);
        //}}}

    } //}}}
    { //{{{Microphone
        memset(temp, 0, BUFFR);
        memset(MicText, 0, BUFFR);
        { //{{{ Actual volume part

            fp = popen("pamixer --default-source --get-volume", "r");
            if(!fp){
                fprintf(stderr, "Cannot open volume function\n");
                exit(1);
            }
            char reading[2];
            while (fgets(reading, sizeof(reading), fp) != NULL) {
               temp[strlen(temp)] = reading[0]; 
            }
            strcpy(MicText, temp);
            MicText[strlen(MicText) - 1] = 0;
            int p = 0;
            MicQ = 0;
            while(temp[p] && temp[p] != '\n')
                MicQ = MicQ * 10 + temp[p++] - '0';
            //printf("%i %s", MicQ, temp);
        } 
        pclose(fp);
        //}}}
        { //{{{ Get muted part
            memset(temp, 0, BUFFR);
            fp = popen("pamixer --default-source --get-mute", "r");
            if(!fp){
                fprintf(stderr, "Cannot open volume function\n");
                exit(1);
            }
            char reading[2];
            while (fgets(reading, sizeof(reading), fp) != NULL) {
               temp[strlen(temp)] = reading[0]; 
            }
            if(temp[0] == 't'){
                strcat(MicText, "#"); isMute = 1;}
            else if(temp[0] == 'f'){
                strcat(MicText, "="); isMute = 0;} 
            else
                strcat(MicText, "?");
        } 
        pclose(fp);
        //}}}

    } //}}}
    { //{{{Time
        memset(temp, 0, BUFFR);
        memset(TimeText, 0, BUFFR);

        fp = popen("date +\"%H:%M:%S %Z\"", "r");
        if(!fp){
            fprintf(stderr, "Cannot open time function\n");
            exit(1);
        }
        char reading[2];
        while (fgets(reading, sizeof(reading), fp) != NULL) {
           temp[strlen(temp)] = reading[0]; 
        }
        strcpy(TimeText, temp);
        if(TimeText[strlen(TimeText)-1] == '\n')
            TimeText[strlen(TimeText)-1] = 0;
        pclose(fp);
        
    } //}}}
    { //{{{Date
        memset(temp, 0, BUFFR);
        memset(DateText, 0, BUFFR);

        fp = popen("date +\"%y/%m/%d %a\"", "r");
        if(!fp){
            fprintf(stderr, "Cannot open date function\n");
            exit(1);
        }
        char reading[2];
        while (fgets(reading, sizeof(reading), fp) != NULL) {
           temp[strlen(temp)] = reading[0]; 
        }
        strcpy(DateText, temp);
        if(DateText[strlen(DateText)-1] == '\n')
            DateText[strlen(DateText)-1] = 0;
        pclose(fp);
    } //}}}
    { //{{{SCTime
        memset(temp, 0, BUFFR);
        memset(SCTimeText, 0, BUFFR);

        fp = popen("cyraTime e", "r");
        if(!fp){
            fprintf(stderr, "Cannot open time function\n");
            exit(1);
        }
        char reading[2];
        while (fgets(reading, sizeof(reading), fp) != NULL) {
           temp[strlen(temp)] = reading[0]; 
        }
        strcpy(SCTimeText, temp);
        if(SCTimeText[strlen(SCTimeText)-1] == '\n')
            SCTimeText[strlen(SCTimeText)-1] = 0;
        for(int i = 0; i < strlen(SCTimeText); i ++){
            if(SCTimeText[i] >= 'a' && SCTimeText[i] <= 'z' && SCTimeText[i] != 'x')
                SCTimeText[i] -= ' ';
        }
        pclose(fp);
        
    } //}}}
    { //{{{VPN
        isVPN = 0;
	if(0){
        memset(temp, 0, BUFFR);

        fp = popen("vpnopen", "r");
        if(!fp){
            fprintf(stderr, "Cannot open VPN function\n");
            exit(1);
        }
        int tp=0; 
        char reading[2];
        while (fgets(reading, sizeof(reading), fp) != NULL) {
           temp[tp] = reading[0]; 
           tp= tp+1;
        }
        if(temp[0] == '1'){
            //printf("n\n");
            isVPN = 0;
        }
        else{
            //printf("y\n");
            isVPN = 1;
        }
        pclose(fp);
	}
    } //}}}


}//}}}


int main() {
        BrighText = malloc(BUFFR);
        BatteryText = malloc(BUFFR);
        VolumeText = malloc(BUFFR);
        MicText = malloc(BUFFR);
        TimeText = malloc(BUFFR);
        DateText = malloc(BUFFR);
        SCTimeText = malloc(BUFFR);
        PingText = malloc(BUFFR);
        LipText = malloc(BUFFR);
        PipText = malloc(BUFFR);

        strncpy(PingText, "30P", 4);
        strncpy(LipText, "0.0.0.0", 16);
        strncpy(PipText, "1.2.3.4", 16);
        topText();
        Display *display;
        Window window;
        XWMHints *wmHints;
        XEvent event;
        int screen;
        GC gc;

            
        XftFont *Sfont, *Bfont;
        XftDraw *draw;
        XGlyphInfo glyph_info;
        XftColor color;
        Colormap colormap;


        Window root_return, child_return;
        int root_x, root_y;
        int win_x, win_y, old_x, old_y;
        unsigned int mask_return;
        
        enum PossibleModes actMode = Basic;

        /* open connection with the server */
        display = XOpenDisplay(NULL);
        if (display == NULL) {
                fprintf(stderr, "Cannot open display\n");
                exit(1);
        }

        screen = DefaultScreen(display);

        const int WIN_X = (CORNR & 1)? DisplayWidth(display, screen) - WIDTH - 10 : 10;
        const int WIN_Y = (CORNR < 2)? 10 : DisplayHeight(display, screen) - HEIGT - 10;      

        /* create window */
        window = XCreateSimpleWindow(display, RootWindow(display, screen), WIN_X, WIN_Y, WIN_WIDTH, WIN_HEIGHT,
                WIN_BORDER, BlackPixel(display, screen), WhitePixel(display, screen));

        wmHints = XAllocWMHints();
        wmHints->input = False;  // Suggest to the window manager not to focus this window
        wmHints->flags = InputHint;

        gc = XCreateGC(display, window, 0, NULL);

        /* process window close event through event handler so XNextEvent does not fail */
        Atom del_window = XInternAtom(display, "WM_DELETE_WINDOW", 0);
        XSetWMProtocols(display, window, &del_window, 1);
        
        /* Define the Font aspects */
        Sfont = XftFontOpenName(display, screen, SFONT);
        if (Sfont == NULL) {
            fprintf(stderr, "Unable to load font\n");
            return 1;
        }
        Bfont = XftFontOpenName(display, screen, BFONT);
        if (Bfont == NULL) {
            fprintf(stderr, "Unable to load font\n");
            return 1;
        }
        XGlyphInfo extents, timeExtents;
        XftTextExtentsUtf8(display, Bfont, (XftChar8*)TimeText, strlen(TimeText), &timeExtents);
        

        colormap = DefaultColormap(display, screen);
        draw = XftDrawCreate(display, window, DefaultVisual(display, screen), colormap);
        XRenderColor Bcolor = BCOLR; 
        XRenderColor Scolor = SCOLR; 
        XRenderColor Icolor = ICOLR; 
        XRenderColor Dcolor = DCOLR; 
        XColor Fcolor = FCOLR;
        XColor Vcolor = VCOLR; 
        XColor Lcolor = LCOLR; 
        XColor Kcolor = KCOLR; 
        XSelectInput(display, window, ExposureMask | KeyPressMask | FocusChangeMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask);


        /* display the window */
        XMapWindow(display, window);

        XClassHint class_hint;
        class_hint.res_name = "shwr";
        class_hint.res_class = "shwr";
        XSetClassHint(display, window, &class_hint);

        

        int timestart = (int)time(NULL);
        /* event loop */
        while (/*(int)time(NULL) - timestart < TIMER || (isFocused && isInteracted)*/1) {
            Window focused;
            int revert_to;
            XGetInputFocus(display, &focused, &revert_to);
            if(isFocused == 1 && (window != focused))
                goto breakout;
            isFocused = (window == focused);

            //printf("%i %i %i\n", isFocused, isInteracted, (int)time(NULL) - timestart);
            topText();
                    //{{{ draw the window
                if(isVPN){
                    XAllocColor(display, colormap, &Vcolor);
                    XSetForeground(display, gc, Vcolor.pixel);
                }else{
                    XAllocColor(display, colormap, &Fcolor);
                    XSetForeground(display, gc, Fcolor.pixel);
                }
                
                // Draw Background
                XFillRectangle(display, window, gc, RECT_X, RECT_Y, RECT_WIDTH, RECT_HEIGHT);

                if(actMode == Brightness)
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Icolor, &color);
                else
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Scolor, &color);
                XftDrawStringUtf8(draw, &color, Sfont,   0, 0 + Sfont->ascent, (FcChar8 *)BrighText, strlen(BrighText));
               
                if(actMode == Battery)
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Icolor, &color);
                else
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Scolor, &color);
                XftTextExtentsUtf8(display, Sfont, (XftChar8*)BatteryText, strlen(BatteryText), &extents);
                XftDrawStringUtf8(draw, &color, Sfont, WIDTH - extents.width, 0 + Sfont->ascent, (FcChar8 *)BatteryText, strlen(BatteryText));

                if(actMode == IP)
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Icolor, &color);
                else
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Scolor, &color);
                XftTextExtentsUtf8(display, Sfont, (XftChar8*)BatteryText, strlen(PingText), &extents);
                XftDrawStringUtf8(draw, &color, Sfont, WIDTH - extents.width, 2.2 * Sfont->ascent, (FcChar8 *)PingText, strlen(PingText));


                if(actMode == Volume)
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Icolor, &color);
                else
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Scolor, &color);
                XftTextExtentsUtf8(display, Sfont, (XftChar8*)VolumeText, strlen(VolumeText), &extents);
                XftDrawStringUtf8(draw, &color, Sfont, 0, HEIGT - extents.height*2 + Sfont->ascent, (FcChar8 *)VolumeText, strlen(VolumeText));

                if(actMode == Mic)
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Icolor, &color);
                else
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Scolor, &color);
                XftTextExtentsUtf8(display, Sfont, (XftChar8*)MicText, strlen(MicText), &extents);
                XftDrawStringUtf8(draw, &color, Sfont, WIDTH - extents.width, HEIGT - extents.height*2 + Sfont->ascent, (FcChar8 *)MicText, strlen(MicText));
               
                XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Dcolor, &color); 
                XftTextExtentsUtf8(display, Sfont, (XftChar8*)DateText, strlen(DateText), &extents);
                XftDrawStringUtf8(draw, &color, Sfont, WIDTH/2 - extents.width/2, HEIGT/2 + timeExtents.height/2 + Sfont->ascent, (FcChar8 *)DateText, strlen(DateText));
                XftTextExtentsUtf8(display, Sfont, (XftChar8*)SCTimeText, strlen(SCTimeText), &extents);
                XftDrawStringUtf8(draw, &color, Sfont, WIDTH/2 - extents.width/2, HEIGT/2 - timeExtents.height*3/2 + Sfont->ascent, (FcChar8 *)SCTimeText, strlen(SCTimeText));
    
                XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Bcolor, &color);
                XftDrawStringUtf8(draw, &color, Bfont, WIDTH/2 - timeExtents.width/2,HEIGT/2 - timeExtents.height + Bfont->ascent, (FcChar8 *)TimeText, strlen(TimeText));

                XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Scolor, &color);
                if(actMode == Battery || actMode == Brightness){
                    XAllocColor(display, colormap, &Lcolor);
                    XSetForeground(display, gc, Lcolor.pixel);
                    XFillRectangle(display, window, gc, WIDTH/4, 10, WIDTH/2, 10);
                    XAllocColor(display, colormap, &Kcolor);
                    XSetForeground(display, gc, Kcolor.pixel);
                    XFillRectangle(display, window, gc, WIDTH/4 + (SliderValue * WIDTH/2) / 100, 7, 10, 16);
                    char * Text = (actMode == Battery)? "WHAT?" : "Brightness";
                    XftTextExtentsUtf8(display, Sfont, (XftChar8*)Text, strlen(Text), &extents);
                    XftDrawStringUtf8(draw, &color, Sfont, WIDTH/2 - extents.width/2, 3*HEIGT/16, (FcChar8 *)Text, strlen(Text));
                    if(actMode == Brightness && OldSliderValue != SliderValue){
                        char setValue[BUFFR] = "brightnessctl set ";
                        sprintf(setValue, "brightnessctl set %i >> /dev/null", (int)(SliderValue * 2.56));
                        popen(setValue, "w");
                    }
                    // Implementing the battery slider is left as an exercise to the reader!
                }
                if(actMode == Volume || actMode == Mic){
                    XAllocColor(display, colormap, &Lcolor);
                    XSetForeground(display, gc, Lcolor.pixel);
                    XFillRectangle(display, window, gc, WIDTH/4, HEIGT - 20, WIDTH/2, 10);
                    XAllocColor(display, colormap, &Kcolor);
                    XSetForeground(display, gc, Kcolor.pixel);
                    XFillRectangle(display, window, gc, WIDTH/4 + (SliderValue * WIDTH/2) / 100, HEIGT - 23, 10, 16);
                    char * Text = (actMode == Volume)? "Volume" : "Microphone";
                    XftTextExtentsUtf8(display, Sfont, (XftChar8*)Text, strlen(Text), &extents);
                    XftDrawStringUtf8(draw, &color, Sfont, WIDTH/2 - extents.width/2, 27*HEIGT/32, (FcChar8 *)Text, strlen(Text));
                    if(actMode == Volume && OldSliderValue != SliderValue){
                        char setValue[BUFFR] = "pamixer --get-volume ";
                        sprintf(setValue, "pamixer --set-volume %i", SliderValue);
                        popen(setValue, "w");popen("", "r");
                    }
                    else if(actMode == Mic && OldSliderValue != SliderValue){
                        char setValue[BUFFR] = "pamixer --get-volume ";
                        sprintf(setValue, "pamixer --default-source --set-volume %i", SliderValue);
                        popen(setValue, "w");popen("", "r");
                    }
                }
                if(actMode == IP){
                    XftColorAllocValue(display, DefaultVisual(display, screen), colormap, &Scolor, &color);
                    XftTextExtentsUtf8(display, Sfont, (XftChar8*)BatteryText, strlen(LipText), &extents);
                    XftDrawStringUtf8(draw, &color, Sfont, WIDTH/2 - extents.width/4, 0 + Sfont->ascent, (FcChar8 *)LipText, strlen(LipText));
                    XftDrawStringUtf8(draw, &color, Sfont, WIDTH/2 - extents.width/4,2.2* Sfont->ascent, (FcChar8 *)PipText, strlen(PipText));
                }

                
                //}}} 
                XQueryPointer(display, window, &root_return, &child_return, &root_x, &root_y, &win_x, &win_y, &mask_return);
                if(isPressed && (old_x - win_x <= 100 && old_x - win_x >= -100) && (old_y - win_y <= 100 && old_y - win_y >= -100))
                        isHold = 1;
                else isHold = 0;
                //printf("%i %i %i\n", old_x - win_x, old_y - win_y, isHold);
                old_x = win_x; old_y = win_y;
                if(isPressed){
                    //  Get sliders
                     if((win_y <         40) && (win_x < WIDTH/8) && win_x && win_y){
                         if(actMode != Brightness)
                            actMode = Brightness; SliderValue = BrightnessQ; OldSliderValue = SliderValue;
                     }
                else if((win_y <         40) && (win_x > 7*WIDTH/8)){
                        actMode = Battery; SliderValue = BatteryQ; OldSliderValue = SliderValue;}
                else if((win_y <         80) && (win_x > 7*WIDTH/8)){
                        getIPs();
                        actMode = IP;}
                else if((win_y > HEIGT - 40) && (win_x < WIDTH/8)){
                    if(actMode != Volume){
                        actMode = Volume; SliderValue = VolumeQ; OldSliderValue = SliderValue;}
                    else if(!isHold && isPressed){
                        if(isDeaf)
                        popen("pamixer -u", "w");
                    else
                        popen("pamixer -m", "w");}
                }
                else if((win_y > HEIGT - 40) && (win_x > 7*WIDTH/8)){
                    if(actMode != Mic){
                        actMode = Mic; SliderValue = MicQ; OldSliderValue = SliderValue;}
                    else if(!isHold && isPressed){
                        if(isMute)
                        popen("pamixer --default-source -u", "w");
                    else
                        popen("pamixer --default-source -m", "w");}
                }
                else if(((win_y <         40) && (win_x > WIDTH/8) && (win_x < 7*WIDTH/8) && (actMode == Brightness || actMode == Battery)) ||
                        ((win_y > HEIGT - 40) && (win_x > WIDTH/8) && (win_x < 7*WIDTH/8) && (actMode == Volume     || actMode == Mic)) 
                        ){
                    OldSliderValue = SliderValue;
                    timestart = (int)time(NULL) + TIMER - 1;
                    if(win_x < WIDTH/4)
                        SliderValue = 0;
                    else if(win_x > 3*WIDTH/4)
                        SliderValue = 100;
                    else
                        SliderValue = 100*(win_x - WIDTH/4)/(WIDTH/2);
                }
                else
                    actMode = Basic;
                //printf("%i %i %i \n", win_x, win_y, actMode);
                }

                while (XPending(display)) {
                XNextEvent(display, &event);
                switch (event.type) {
                        case KeyPress:
                            if(isInteracted)
                                continue;
                            else goto breakout;
                        case ButtonPress:
                            old_x = -2000;
                            old_y = -2000;
                            isInteracted = 1;
                            isPressed = 1; break;
                        case ButtonRelease: isPressed = 0; isHold = 0; break;
                        default: continue;
                }
                }
        }
    breakout:

        /* destroy window */
        XDestroyWindow(display, window);

        /* close connection to server */
        XCloseDisplay(display);
        free(BrighText);
        free(BatteryText);
        free(VolumeText); 
        free(MicText);
        free(TimeText);
        free(DateText);
        free(SCTimeText);
        return 0;


}

