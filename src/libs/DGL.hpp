#pragma once
#ifndef DLG_DGL_HPP
#define DLG_DGL_HPP

// DLG 1.0 - DLS Graphics Library
// Single-header 2D library. C++17.
// Linux:   g++ main.cpp -std=c++17 -O2 -lX11
// Windows: g++ main.cpp -std=c++17 -O2 -lgdi32 -luser32 -lwinmm

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include <random>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#elif defined(__linux__)
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#else
#error "DLG 1.0 supports Windows and Linux."
#endif

namespace DLG {

    // -----------------------------------------------------------------------------
    // Basic types
    // -----------------------------------------------------------------------------

    struct Color {
        uint8_t r, g, b, a;
        constexpr Color(uint8_t red=0, uint8_t green=0, uint8_t blue=0, uint8_t alpha=255)
        : r(red), g(green), b(blue), a(alpha) {}
    };

    namespace Colors {
        constexpr Color Black{0,0,0}, White{255,255,255}, Red{255,60,60};
        constexpr Color Green{70,210,100}, Blue{70,130,255}, Yellow{255,220,70};
        constexpr Color Gray{128,128,128}, DarkGray{45,45,45};
        constexpr Color Transparent{0,0,0,0};
    }

    struct Vec2 {
        float x=0.0f, y=0.0f;
        constexpr Vec2() = default;
        constexpr Vec2(float X, float Y) : x(X), y(Y) {}
        Vec2 operator+(Vec2 v) const { return {x+v.x,y+v.y}; }
        Vec2 operator-(Vec2 v) const { return {x-v.x,y-v.y}; }
        Vec2 operator*(float s) const { return {x*s,y*s}; }
        float length() const { return std::sqrt(x*x+y*y); }
    };

    struct Rect {
        int x=0, y=0, w=0, h=0;
        bool contains(int px,int py) const {
            return px>=x && py>=y && px<x+w && py<y+h;
        }
    };

    struct Circle {
        float x=0, y=0, radius=0;
    };

    struct Sprite {
        int width=0, height=0;
        std::vector<Color> pixels;
        bool valid() const { return width>0 && height>0 &&
            pixels.size()==static_cast<size_t>(width)*height; }
    };

    struct KeyState {
        bool down=false, pressed=false, released=false;
    };

    class Random {
        std::mt19937 engine{std::random_device{}()};
    public:
        int integer(int min,int max) {
            if(min>max) std::swap(min,max);
            return std::uniform_int_distribution<int>(min,max)(engine);
        }
        float real(float min,float max) {
            if(min>max) std::swap(min,max);
            return std::uniform_real_distribution<float>(min,max)(engine);
        }
    };

    // -----------------------------------------------------------------------------
    // Window, software renderer and input
    // -----------------------------------------------------------------------------

    class Window {
    public:
        Window(const std::string& title, int w, int h)
        : title_(title), width_(std::max(1,w)), height_(std::max(1,h)),
        pixels_(static_cast<size_t>(width_)*height_, Colors::Black) {
            #ifdef _WIN32
            instance_=GetModuleHandleA(nullptr);
            WNDCLASSA wc{};
            wc.lpfnWndProc=&Window::WndProc;
            wc.hInstance=instance_;
            wc.lpszClassName="DLG_1_0_WINDOW";
            wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
            wc.style=CS_HREDRAW|CS_VREDRAW;
            RegisterClassA(&wc);
            RECT r{0,0,width_,height_};
            AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
            hwnd_=CreateWindowA(wc.lpszClassName,title.c_str(),WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,
                                nullptr,nullptr,instance_,this);
            if(hwnd_) { ShowWindow(hwnd_,SW_SHOW); UpdateWindow(hwnd_); }
            #elif defined(__linux__)
            xdisplay_=XOpenDisplay(nullptr);
            if(xdisplay_) {
                int screen=DefaultScreen(xdisplay_);
                xwindow_=XCreateSimpleWindow(xdisplay_,RootWindow(xdisplay_,screen),
                                             50,50,width_,height_,1,BlackPixel(xdisplay_,screen),
                                             BlackPixel(xdisplay_,screen));
                XStoreName(xdisplay_,xwindow_,title.c_str());
                XSelectInput(xdisplay_,xwindow_,ExposureMask|KeyPressMask|KeyReleaseMask|
                ButtonPressMask|ButtonReleaseMask|PointerMotionMask|StructureNotifyMask);
                wm_delete_=XInternAtom(xdisplay_,"WM_DELETE_WINDOW",False);
                XSetWMProtocols(xdisplay_,xwindow_,&wm_delete_,1);
                gc_=XCreateGC(xdisplay_,xwindow_,0,nullptr);
                visual_=DefaultVisual(xdisplay_,screen);
                depth_=DefaultDepth(xdisplay_,screen);
                XMapWindow(xdisplay_,xwindow_);
                XFlush(xdisplay_);
            }
            #endif
            lastFrame_=Clock::now();
        }

        ~Window() {
            #ifdef _WIN32
            if(hwnd_) DestroyWindow(hwnd_);
            #elif defined(__linux__)
            if(xdisplay_) {
                if(gc_) XFreeGC(xdisplay_,gc_);
                if(xwindow_) XDestroyWindow(xdisplay_,xwindow_);
                XCloseDisplay(xdisplay_);
            }
            #endif
        }

        Window(const Window&)=delete;
        Window& operator=(const Window&)=delete;

        bool isOpen() const { return open_; }
        int getWidth() const { return width_; }
        int getHeight() const { return height_; }
        float deltaTime() const { return deltaTime_; }
        float getFPS() const { return fps_; }
        const std::string& getTitle() const { return title_; }

        void setTitle(const std::string& title) {
            title_=title;
            #ifdef _WIN32
            if(hwnd_) SetWindowTextA(hwnd_,title.c_str());
            #elif defined(__linux__)
            if(xdisplay_ && xwindow_) XStoreName(xdisplay_,xwindow_,title.c_str());
            #endif
        }

        void pollEvents() {
            for(auto& k:keys_) { k.pressed=false; k.released=false; }
            mousePressed_=mouseReleased_=false;
            #ifdef _WIN32
            MSG msg;
            while(PeekMessageA(&msg,nullptr,0,0,PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
            #elif defined(__linux__)
            if(xdisplay_) while(XPending(xdisplay_)) {
                XEvent e; XNextEvent(xdisplay_,&e);
                switch(e.type) {
                    case ClientMessage:
                        if(static_cast<Atom>(e.xclient.data.l[0])==wm_delete_) open_=false;
                        break;
                    case DestroyNotify: open_=false; break;
                    case ConfigureNotify:
                        if(e.xconfigure.width>0 && e.xconfigure.height>0 &&
                            (e.xconfigure.width!=width_ || e.xconfigure.height!=height_))
                            resize(e.xconfigure.width,e.xconfigure.height);
                        break;
                    case MotionNotify:
                        mouseX_=e.xmotion.x; mouseY_=e.xmotion.y; break;
                    case ButtonPress:
                        mouseX_=e.xbutton.x; mouseY_=e.xbutton.y;
                        if(e.xbutton.button==Button1) { mouseDown_=true; mousePressed_=true; }
                        if(e.xbutton.button==Button3) rightMouseDown_=true;
                        if(e.xbutton.button==Button4) wheel_++;
                        if(e.xbutton.button==Button5) wheel_--;
                        break;
                    case ButtonRelease:
                        mouseX_=e.xbutton.x; mouseY_=e.xbutton.y;
                        if(e.xbutton.button==Button1) { mouseDown_=false; mouseReleased_=true; }
                        if(e.xbutton.button==Button3) rightMouseDown_=false;
                        break;
                    case KeyPress: {
                        KeySym sym=XLookupKeysym(&e.xkey,0);
                        int key=translateKey(sym);
                        if(key>=0 && key<static_cast<int>(keys_.size())) {
                            if(!keys_[key].down) keys_[key].pressed=true;
                            keys_[key].down=true;
                        }
                        char buf[32]; KeySym ks; XLookupString(&e.xkey,buf,sizeof(buf),&ks,nullptr);
                        for(int i=0;i<32 && buf[i];++i) textInput_.push_back(buf[i]);
                        break;
                    }
                    case KeyRelease: {
                        if(XPending(xdisplay_)) {
                            XEvent next; XPeekEvent(xdisplay_,&next);
                            if(next.type==KeyPress && next.xkey.keycode==e.xkey.keycode) break;
                        }
                        int key=translateKey(XLookupKeysym(&e.xkey,0));
                        if(key>=0 && key<static_cast<int>(keys_.size())) {
                            keys_[key].down=false; keys_[key].released=true;
                        }
                        break;
                    }
                }
            }
            #endif
            auto now=Clock::now();
            deltaTime_=std::chrono::duration<float>(now-lastFrame_).count();
            lastFrame_=now;
            if(deltaTime_>0.000001f) fps_=1.0f/deltaTime_;
        }

        bool keyDown(int key) const { return key>=0 && key<(int)keys_.size() && keys_[key].down; }
        bool keyPressed(int key) const { return key>=0 && key<(int)keys_.size() && keys_[key].pressed; }
        bool keyReleased(int key) const { return key>=0 && key<(int)keys_.size() && keys_[key].released; }
        int mouseX() const { return mouseX_; }
        int mouseY() const { return mouseY_; }
        bool mouseDown() const { return mouseDown_; }
        bool mousePressed() const { return mousePressed_; }
        bool mouseReleased() const { return mouseReleased_; }
        bool rightMouseDown() const { return rightMouseDown_; }
        int mouseWheel() const { return wheel_; }
        void resetMouseWheel() { wheel_=0; }
        std::string takeTextInput() { std::string s=textInput_; textInput_.clear(); return s; }

        void clear(Color color=Colors::Black) {
            std::fill(pixels_.begin(),pixels_.end(),color);
        }

        void setPixel(int x,int y,Color c) {
            if(x<0 || y<0 || x>=width_ || y>=height_) return;
            Color& dst=pixels_[static_cast<size_t>(y)*width_+x];
            if(c.a==255) dst=c;
            else if(c.a!=0) {
                unsigned a=c.a, ia=255-a;
                dst.r=static_cast<uint8_t>((c.r*a+dst.r*ia)/255);
                dst.g=static_cast<uint8_t>((c.g*a+dst.g*ia)/255);
                dst.b=static_cast<uint8_t>((c.b*a+dst.b*ia)/255);
                dst.a=255;
            }
        }

        void fillRect(int x,int y,int w,int h,Color c) {
            int x0=std::max(0,x), y0=std::max(0,y);
            int x1=std::min(width_,x+w), y1=std::min(height_,y+h);
            for(int py=y0;py<y1;++py)
                for(int px=x0;px<x1;++px) setPixel(px,py,c);
        }

        void drawRect(int x,int y,int w,int h,Color c,int thickness=1) {
            if(w<=0||h<=0||thickness<=0) return;
            fillRect(x,y,w,thickness,c); fillRect(x,y+h-thickness,w,thickness,c);
            fillRect(x,y,thickness,h,c); fillRect(x+w-thickness,y,thickness,h,c);
        }

        void drawLine(int x0,int y0,int x1,int y1,Color c) {
            int dx=std::abs(x1-x0), sx=x0<x1?1:-1;
            int dy=-std::abs(y1-y0), sy=y0<y1?1:-1, err=dx+dy;
            for(;;) {
                setPixel(x0,y0,c);
                if(x0==x1&&y0==y1) break;
                int e2=2*err;
                if(e2>=dy) { err+=dy; x0+=sx; }
                if(e2<=dx) { err+=dx; y0+=sy; }
            }
        }

        void fillCircle(int cx,int cy,int radius,Color c) {
            if(radius<0) return;
            for(int y=-radius;y<=radius;++y) {
                int x=(int)std::sqrt((double)radius*radius-(double)y*y);
                fillRect(cx-x,cy+y,2*x+1,1,c);
            }
        }

        void drawCircle(int cx,int cy,int radius,Color c) {
            int x=radius,y=0,err=0;
            while(x>=y) {
                setPixel(cx+x,cy+y,c); setPixel(cx+y,cy+x,c);
                setPixel(cx-y,cy+x,c); setPixel(cx-x,cy+y,c);
                setPixel(cx-x,cy-y,c); setPixel(cx-y,cy-x,c);
                setPixel(cx+y,cy-x,c); setPixel(cx+x,cy-y,c);
                if(err<=0) { ++y; err+=2*y+1; }
                if(err>0) { --x; err-=2*x+1; }
            }
        }

        void fillTriangle(Vec2 a,Vec2 b,Vec2 c,Color color) {
            float minX=std::min({a.x,b.x,c.x}), maxX=std::max({a.x,b.x,c.x});
            float minY=std::min({a.y,b.y,c.y}), maxY=std::max({a.y,b.y,c.y});
            auto edge=[](Vec2 p,Vec2 q,float x,float y) {
                return (x-p.x)*(q.y-p.y)-(y-p.y)*(q.x-p.x);
            };
            float area=edge(a,b,c.x,c.y);
            if(std::abs(area)<0.0001f) return;
            for(int y=(int)std::floor(minY);y<=(int)std::ceil(maxY);++y)
                for(int x=(int)std::floor(minX);x<=(int)std::ceil(maxX);++x) {
                    float e1=edge(a,b,x+0.5f,y+0.5f);
                    float e2=edge(b,c,x+0.5f,y+0.5f);
                    float e3=edge(c,a,x+0.5f,y+0.5f);
                    if((area>0 && e1>=0&&e2>=0&&e3>=0) ||
                        (area<0 && e1<=0&&e2<=0&&e3<=0)) setPixel(x,y,color);
                }
        }

        // Built-in 5x7 bitmap font. Supports ASCII; unknown characters become '?'.
        void drawText(int x,int y,const std::string& text,Color color=Colors::White,int scale=2) {
            if(scale<1) scale=1;
            int cursor=x;
            for(unsigned char ch:text) {
                if(ch=='\n') { y+=8*scale; cursor=x; continue; }
                const uint8_t* glyph=glyphFor(ch);
                for(int row=0;row<7;++row)
                    for(int col=0;col<5;++col)
                        if(glyph[row]&(1<<(4-col))) fillRect(cursor+col*scale,y+row*scale,scale,scale,color);
                        cursor+=6*scale;
            }
        }

        bool button(int x,int y,int w,int h,const std::string& label,
                    Color normal=Color(65,75,95),Color hover=Color(90,115,155),
                    Color text=Colors::White) {
            Rect r{x,y,w,h}; bool over=r.contains(mouseX_,mouseY_);
            fillRect(x,y,w,h,over?hover:normal);
            drawRect(x,y,w,h,Color(180,190,205));
            int tw=(int)label.size()*12;
            drawText(x+(w-tw)/2,y+(h-14)/2,label,text,2);
            return over && mousePressed_;
                    }

                    bool checkbox(int x,int y,int size,const std::string& label,bool& value) {
                        Rect r{x,y,size,size};
                        drawRect(x,y,size,size,Color(210,210,210));
                        if(value) {
                            fillRect(x+4,y+4,size-8,size-8,Color(70,190,110));
                            drawLine(x+5,y+size/2,x+size/2,y+size-6,Colors::White);
                            drawLine(x+size/2,y+size-6,x+size-4,y+4,Colors::White);
                        }
                        drawText(x+size+9,y+(size-14)/2,label,Colors::White,2);
                        if(r.contains(mouseX_,mouseY_) && mousePressed_) { value=!value; return true; }
                        return false;
                    }

                    bool slider(int x,int y,int w,float& value,float minValue=0.0f,float maxValue=1.0f) {
                        if(maxValue<=minValue) return false;
                        fillRect(x,y+7,w,4,Color(90,95,110));
                        float t=std::clamp((value-minValue)/(maxValue-minValue),0.0f,1.0f);
                        int knob=x+(int)(t*w);
                        fillCircle(knob,y+9,8,Color(100,170,255));
                        bool changed=false;
                        if(mouseDown_ && mouseY_>=y-5 && mouseY_<=y+22 &&
                            mouseX_>=x-8 && mouseX_<=x+w+8) {
                            value=minValue+(maxValue-minValue)*std::clamp((mouseX_-x)/(float)w,0.0f,1.0f);
                        changed=true;
                            }
                            return changed;
                    }

                    bool dropdown(int x,int y,int w,int h,const std::vector<std::string>& items,
                                  int& selected) {
                        if(items.empty()) return false;
                        selected=std::clamp(selected,0,(int)items.size()-1);
                        fillRect(x,y,w,h,Color(55,65,85)); drawRect(x,y,w,h,Colors::White);
                        drawText(x+8,y+(h-14)/2,items[selected],Colors::White,2);
                        drawText(x+w-20,y+(h-14)/2,"v",Colors::White,2);
                        if(Rect{x,y,w,h}.contains(mouseX_,mouseY_) && mousePressed_) {
                            dropdownOpen_=!dropdownOpen_; dropdownY_=y+h; dropdownX_=x;
                            dropdownW_=w; dropdownH_=h; dropdownItems_=items;
                        } else if(mousePressed_ && dropdownOpen_) {
                            bool changed=false;
                            for(size_t i=0;i<dropdownItems_.size();++i) {
                                Rect r{dropdownX_,dropdownY_+(int)i*dropdownH_,dropdownW_,dropdownH_};
                                if(r.contains(mouseX_,mouseY_)) { selected=(int)i; changed=true; break; }
                            }
                            dropdownOpen_=false;
                            return changed;
                        }
                        if(dropdownOpen_) {
                            for(size_t i=0;i<dropdownItems_.size();++i) {
                                int yy=dropdownY_+(int)i*dropdownH_;
                                fillRect(dropdownX_,yy,dropdownW_,dropdownH_,Color(45,55,75));
                                drawRect(dropdownX_,yy,dropdownW_,dropdownH_,Color(130,140,160));
                                drawText(dropdownX_+8,yy+(dropdownH_-14)/2,dropdownItems_[i],Colors::White,2);
                            }
                        }
                        return false;
                                  }

                                  bool textInput(int x,int y,int w,int h,std::string& value,
                                                 const std::string& placeholder="") {
                                      Rect r{x,y,w,h};
                                      if(mousePressed_) inputFocused_=r.contains(mouseX_,mouseY_);
                                      fillRect(x,y,w,h,Color(35,40,52));
                                      drawRect(x,y,w,h,inputFocused_?Color(90,160,255):Color(130,135,150),2);
                                      std::string shown=value.empty()&&!inputFocused_?placeholder:value;
                                      drawText(x+8,y+(h-14)/2,shown,value.empty()&&!inputFocused_?Color(125,130,145):Colors::White,2);
                                      if(inputFocused_) {
                                          std::string typed=takeTextInput();
                                          for(unsigned char ch:typed) {
                                              if(ch==8) { if(!value.empty()) value.pop_back(); }
                                              else if(ch>=32 && ch<127 && value.size()<256) value.push_back((char)ch);
                                          }
                                          if(keyPressed(8)) { if(!value.empty()) value.pop_back(); }
                                          if(keyPressed(13)) { inputFocused_=false; return true; }
                                      }
                                      return false;
                                                 }

                                                 void drawSprite(const Sprite& sprite,int x,int y,int scale=1) {
                                                     if(!sprite.valid()||scale<1) return;
                                                     for(int sy=0;sy<sprite.height;++sy)
                                                         for(int sx=0;sx<sprite.width;++sx) {
                                                             Color c=sprite.pixels[(size_t)sy*sprite.width+sx];
                                                             if(c.a) fillRect(x+sx*scale,y+sy*scale,scale,scale,c);
                                                         }
                                                 }

                                                 // Loads uncompressed 24-bit or 32-bit BMP files.
                                                 bool loadBMP(const std::string& path,Sprite& out) {
                                                     std::ifstream f(path,std::ios::binary);
                                                     if(!f) return false;
                                                     uint16_t sig=0; f.read((char*)&sig,2);
                                                     if(sig!=0x4D42) return false;
                                                     f.seekg(10); uint32_t offset=0; f.read((char*)&offset,4);
                                                     uint32_t dib=0; f.read((char*)&dib,4);
                                                     if(dib<40) return false;
                                                     int32_t w=0,h=0; uint16_t planes=0,bpp=0; uint32_t compression=0;
                                                     f.read((char*)&w,4); f.read((char*)&h,4);
                                                     f.read((char*)&planes,2); f.read((char*)&bpp,2); f.read((char*)&compression,4);
                                                     if(w<=0||h==0||planes!=1||(bpp!=24&&bpp!=32)||compression!=0) return false;
                                                     int height=std::abs(h);
                                                     if((uint64_t)w*height>16000000ULL) return false;
                                                     int row=((w*(bpp/8)+3)/4)*4;
                                                     out.width=w; out.height=height;
                                                     out.pixels.assign((size_t)w*height,Color(0,0,0,255));
                                                     std::vector<uint8_t> line(row);
                                                     f.seekg(offset);
                                                     for(int sy=0;sy<height;++sy) {
                                                         f.read((char*)line.data(),row); if(!f) return false;
                                                         int dy=h>0?height-1-sy:sy;
                                                         for(int sx=0;sx<w;++sx) {
                                                             size_t p=(size_t)sx*(bpp/8);
                                                             uint8_t b=line[p],g=line[p+1],r=line[p+2];
                                                             uint8_t a=bpp==32?line[p+3]:255;
                                                             out.pixels[(size_t)dy*w+sx]=Color(r,g,b,a);
                                                         }
                                                     }
                                                     return true;
                                                 }

                                                 void display() {
                                                     #ifdef _WIN32
                                                     if(!hwnd_) return;
                                                     HDC dc=GetDC(hwnd_);
                                                     BITMAPINFO bmi{}; bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
                                                     bmi.bmiHeader.biWidth=width_; bmi.bmiHeader.biHeight=-height_;
                                                     bmi.bmiHeader.biPlanes=1; bmi.bmiHeader.biBitCount=32;
                                                     bmi.bmiHeader.biCompression=BI_RGB;
                                                     std::vector<uint32_t> bgra(pixels_.size());
                                                     for(size_t i=0;i<pixels_.size();++i) {
                                                         const Color& c=pixels_[i];
                                                         bgra[i]=(uint32_t(c.a)<<24)|(uint32_t(c.r)<<16)|(uint32_t(c.g)<<8)|c.b;
                                                     }
                                                     RECT client{}; GetClientRect(hwnd_,&client);
                                                     StretchDIBits(dc,0,0,client.right,client.bottom,0,0,width_,height_,
                                                                   bgra.data(),&bmi,DIB_RGB_COLORS,SRCCOPY);
                                                     ReleaseDC(hwnd_,dc);
                                                     #elif defined(__linux__)
                                                     if(!xdisplay_||!xwindow_) return;
                                                     XImage* img=XCreateImage(xdisplay_,visual_,depth_,ZPixmap,0,nullptr,
                                                                              width_,height_,32,0);
                                                     if(!img) return;
                                                     img->data = (char*)std::calloc(
                                                         (size_t)img->bytes_per_line,
                                                                                    height_
                                                     );
                                                     if(!img->data) { img->data=nullptr; XDestroyImage(img); return; }
                                                     for(int y=0;y<height_;++y) for(int x=0;x<width_;++x) {
                                                         const Color& c=pixels_[(size_t)y*width_+x];
                                                         unsigned long rr=scaleChannel(c.r,visual_->red_mask);
                                                         unsigned long gg=scaleChannel(c.g,visual_->green_mask);
                                                         unsigned long bb=scaleChannel(c.b,visual_->blue_mask);
                                                         XPutPixel(img,x,y,rr|gg|bb);
                                                     }
                                                     XPutImage(xdisplay_,xwindow_,gc_,img,0,0,0,0,width_,height_);
                                                     XDestroyImage(img);
                                                     XFlush(xdisplay_);
                                                     #endif
                                                 }

    private:
        using Clock=std::chrono::steady_clock;
        std::string title_;
        int width_,height_;
        std::vector<Color> pixels_;
        bool open_=true;
        std::array<KeyState,256> keys_{};
        int mouseX_=0,mouseY_=0,wheel_=0;
        bool mouseDown_=false,mousePressed_=false,mouseReleased_=false,rightMouseDown_=false;
        std::string textInput_;
        bool inputFocused_=false;
        bool dropdownOpen_=false;
        int dropdownX_=0,dropdownY_=0,dropdownW_=0,dropdownH_=24;
        std::vector<std::string> dropdownItems_;
        Clock::time_point lastFrame_;
        float deltaTime_=0.0f,fps_=0.0f;

        #ifdef _WIN32
        HINSTANCE instance_=nullptr;
        HWND hwnd_=nullptr;
        static LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
            Window* self=reinterpret_cast<Window*>(GetWindowLongPtrA(hwnd,GWLP_USERDATA));
            if(msg==WM_NCCREATE) {
                auto* cs=reinterpret_cast<CREATESTRUCTA*>(lp);
                self=static_cast<Window*>(cs->lpCreateParams);
                SetWindowLongPtrA(hwnd,GWLP_USERDATA,(LONG_PTR)self);
                self->hwnd_=hwnd;
            }
            if(!self) return DefWindowProcA(hwnd,msg,wp,lp);
            switch(msg) {
                case WM_CLOSE: self->open_=false; return 0;
                case WM_DESTROY: self->open_=false; return 0;
                case WM_SIZE: {
                    int w=LOWORD(lp),h=HIWORD(lp);
                    if(w>0&&h>0) self->resize(w,h);
                    return 0;
                }
                case WM_KEYDOWN: case WM_SYSKEYDOWN: {
                    int k=(int)wp&255;
                    if(!(lp&(1LL<<30))) self->keys_[k].pressed=true;
                    self->keys_[k].down=true; return 0;
                }
                case WM_KEYUP: case WM_SYSKEYUP: {
                    int k=(int)wp&255; self->keys_[k].down=false;
                    self->keys_[k].released=true; return 0;
                }
                case WM_CHAR:
                    if(wp>=32&&wp<127) self->textInput_.push_back((char)wp);
                    else if(wp==8||wp==13) self->textInput_.push_back((char)wp);
                    return 0;
                case WM_MOUSEMOVE:
                    self->mouseX_=GET_X_LPARAM(lp); self->mouseY_=GET_Y_LPARAM(lp); return 0;
                case WM_LBUTTONDOWN:
                    self->mouseX_=GET_X_LPARAM(lp); self->mouseY_=GET_Y_LPARAM(lp);
                    self->mouseDown_=true; self->mousePressed_=true; SetCapture(hwnd); return 0;
                case WM_LBUTTONUP:
                    self->mouseX_=GET_X_LPARAM(lp); self->mouseY_=GET_Y_LPARAM(lp);
                    self->mouseDown_=false; self->mouseReleased_=true; ReleaseCapture(); return 0;
                case WM_RBUTTONDOWN: self->rightMouseDown_=true; return 0;
                case WM_RBUTTONUP: self->rightMouseDown_=false; return 0;
                case WM_MOUSEWHEEL: self->wheel_+=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA; return 0;
            }
            return DefWindowProcA(hwnd,msg,wp,lp);
        }
        #elif defined(__linux__)
        Display* xdisplay_=nullptr;
        ::Window xwindow_=0;
        GC gc_=0;
        Atom wm_delete_=0;
        Visual* visual_=nullptr;
        int depth_=0;

        static unsigned long scaleChannel(uint8_t value,unsigned long mask) {
            if(!mask) return 0;
            unsigned long shift=0; while(((mask>>shift)&1UL)==0UL) ++shift;
            unsigned long max=mask>>shift;
            return (((unsigned long)value*max/255)<<shift)&mask;
        }
        static int translateKey(KeySym k) {
            if(k>=XK_a&&k<=XK_z) return (int)(k-XK_a)+'A';
            if(k>=XK_A&&k<=XK_Z) return (int)k;
            if(k>=XK_0&&k<=XK_9) return (int)k;
            switch(k) {
                case XK_Escape:return 27; case XK_Return:return 13; case XK_BackSpace:return 8;
                case XK_Tab:return 9; case XK_space:return 32;
                case XK_Left:return 37; case XK_Up:return 38; case XK_Right:return 39;
                case XK_Down:return 40; case XK_Shift_L:case XK_Shift_R:return 16;
                case XK_Control_L:case XK_Control_R:return 17;
                case XK_Alt_L:case XK_Alt_R:return 18;
                case XK_Delete:return 46; case XK_F1:return 112; case XK_F2:return 113;
                case XK_F3:return 114; case XK_F4:return 115; case XK_F5:return 116;
                case XK_F6:return 117; case XK_F7:return 118; case XK_F8:return 119;
                case XK_F9:return 120; case XK_F10:return 121; case XK_F11:return 122;
                case XK_F12:return 123;
                default:return -1;
            }
        }
        #endif

        void resize(int w,int h) {
            width_=w; height_=h;
            pixels_.assign((size_t)w*h,Colors::Black);
        }

        static const uint8_t* glyphFor(unsigned char c) {
            // 5 columns encoded as five-bit rows, seven rows per glyph.
            static const uint8_t font[96][7]={
                {0,0,0,0,0,0,0},{4,4,4,4,4,0,4},{10,10,10,0,0,0,0},
                {10,31,10,10,31,10,0},{4,15,20,14,5,30,4},{24,25,2,4,8,19,3},
                {12,18,20,8,21,18,13},{4,4,8,0,0,0,0},
                {2,4,8,8,8,4,2},{8,4,2,2,2,4,8},{0,21,14,31,14,21,0},
                {0,4,4,31,4,4,0},{0,0,0,0,4,4,8},{0,0,0,31,0,0,0},
                {0,0,0,0,0,12,12},{1,2,2,4,8,8,16},
                {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},
                {14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
                {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
                {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
                {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
                {0,12,12,0,12,12,0},{0,12,12,0,4,4,8},
                {2,4,8,16,8,4,2},{0,0,31,0,31,0,0},
                {8,4,2,1,2,4,8},{14,17,1,2,4,0,4},
                {14,17,23,21,23,16,14},
                {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
                {14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
                {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
                {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
                {14,4,4,4,4,4,14},{7,2,2,2,2,18,12},
                {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
                {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},
                {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
                {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
                {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
                {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},
                {17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
                {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
                {14,8,8,8,8,8,14},{16,8,8,4,2,2,1},
                {14,2,2,2,2,2,14},{4,10,17,0,0,0,0},
                {0,0,0,0,0,0,31},{8,4,2,0,0,0,0},
                {0,0,14,1,15,17,15},{16,16,22,25,17,17,30},
                {0,0,14,16,16,17,14},{1,1,13,19,17,17,15},
                {0,0,14,17,31,16,14},{6,9,8,28,8,8,8},
                {0,0,15,17,15,1,14},{16,16,22,25,17,17,17},
                {4,0,12,4,4,4,14},{2,0,6,2,2,18,12},
                {16,16,18,20,24,20,18},{12,4,4,4,4,4,14},
                {0,0,26,21,21,21,21},{0,0,22,25,17,17,17},
                {0,0,14,17,17,17,14},{0,0,30,17,30,16,16},
                {0,0,15,17,15,1,1},{0,0,22,25,16,16,16},
                {0,0,15,16,14,1,30},{8,8,28,8,8,9,6},
                {0,0,17,17,17,19,13},{0,0,17,17,17,10,4},
                {0,0,17,17,21,21,10},{0,0,17,10,4,10,17},
                {0,0,17,17,15,1,14},{0,0,31,2,4,8,31},
                {2,4,4,8,4,4,2},{4,4,4,0,4,4,4},{8,4,4,2,4,4,8},
                {0,0,8,21,2,0,0},{0,4,10,17,17,31,0}
            };
            if(c<32||c>127) c='?';
            return font[c-32];
        }
    };

    inline bool intersects(const Rect& a,const Rect& b) {
        return a.x < b.x+b.w && a.x+a.w > b.x &&
        a.y < b.y+b.h && a.y+a.h > b.y;
    }
    inline bool intersects(const Circle& a,const Circle& b) {
        float dx=a.x-b.x,dy=a.y-b.y,r=a.radius+b.radius;
        return dx*dx+dy*dy<=r*r;
    }
    inline bool intersects(const Circle& c,const Rect& r) {
        float x=std::clamp(c.x,(float)r.x,(float)(r.x+r.w));
        float y=std::clamp(c.y,(float)r.y,(float)(r.y+r.h));
        float dx=c.x-x,dy=c.y-y;
        return dx*dx+dy*dy<=c.radius*c.radius;
    }

    class Timer {
        std::chrono::steady_clock::time_point start_=std::chrono::steady_clock::now();
    public:
        void reset() { start_=std::chrono::steady_clock::now(); }
        float seconds() const {
            return std::chrono::duration<float>(std::chrono::steady_clock::now()-start_).count();
        }
    };

    inline void playBeep(unsigned frequency=880,unsigned durationMs=100) {
        #ifdef _WIN32
        Beep(frequency,durationMs);
        #elif defined(__linux__)
        (void)frequency; (void)durationMs;
        // Linux terminal bell is optional and depends on the terminal settings.
        std::fputc('\a',stdout); std::fflush(stdout);
        #endif
    }

} // namespace DLG
#endif // DLG_DGL_HPP
