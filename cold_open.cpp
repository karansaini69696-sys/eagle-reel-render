#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <vector>




namespace {
struct RGB { double r, g, b; };




double clamp01(double x) { return std::clamp(x, 0.0, 1.0); }




double smooth(double a, double b, double x) {
    if (a == b) return x < a ? 0.0 : 1.0;
    const double q = clamp01((x - a) / (b - a));
    return q * q * (3.0 - 2.0 * q);
}




double hash(int x, int y, int frame, int seed) {
    std::uint32_t n = std::uint32_t(x) * 0x8da6b343u
                    ^ std::uint32_t(y) * 0xd8163841u
                    ^ std::uint32_t(frame) * 0xcb1ab31fu
                    ^ std::uint32_t(seed) * 0x165667b1u;
    n ^= n >> 13;
    n *= 0x85ebca6bu;
    n ^= n >> 16;
    n *= 0xc2b2ae35u;
    n ^= n >> 16;
    return double(n) / 4294967295.0;
}




double noise(double x, double y, int frame, int seed) {
    const int ix = int(std::floor(x)), iy = int(std::floor(y));
    const double fx = x - ix, fy = y - iy;
    const double u = fx * fx * (3.0 - 2.0 * fx);
    const double v = fy * fy * (3.0 - 2.0 * fy);
    const double a = hash(ix, iy, frame, seed);
    const double b = hash(ix + 1, iy, frame, seed);
    const double c = hash(ix, iy + 1, frame, seed);
    const double d = hash(ix + 1, iy + 1, frame, seed);
    return (a * (1-u) + b*u) * (1-v) + (c * (1-u) + d*u) * v;
}




double capsule(double x, double y, double ax, double ay, double bx, double by,
               double radius) {
    const double vx = bx-ax, vy = by-ay;
    const double q = std::clamp(((x-ax)*vx+(y-ay)*vy)/(vx*vx+vy*vy), 0.0, 1.0);
    const double dx = x-(ax+q*vx), dy = y-(ay+q*vy);
    return 1.0-smooth(radius*0.75, radius*1.25, std::sqrt(dx*dx+dy*dy));
}




void add(RGB& c, double r, double g, double b, double amount) {
    c.r += r*amount; c.g += g*amount; c.b += b*amount;
}




double segment(double x, double y, double ax, double ay,
               double bx, double by, double radius) {
    return capsule(x,y,ax,ay,bx,by,radius);
}




double titleLetter(int glyph, double x, double y, double stroke) {
    double m = 0.0;
    auto s = [&](double ax,double ay,double bx,double by) {
        return segment(x,y,ax,ay,bx,by,stroke);
    };
    if (glyph == 0) { // E
        m = std::max({s(0,0,0,1), s(0,0,.9,0),
                      s(0,.5,.7,.5), s(0,1,.9,1)});
    } else if (glyph == 1) { // C: circle arc from 35 to 325 degrees.
        const double dx=x-.5, dy=y-.5;
        const double radius=std::sqrt(dx*dx+dy*dy);
        double angle=std::atan2(dy,dx)*180.0/3.14159265358979323846;
        if (angle < 0) angle += 360.0;
        const double arc=(angle>=35.0 && angle<=325.0) ? 1.0 : 0.0;
        m=arc*(1.0-smooth(stroke*.72,stroke*1.28,std::abs(radius-.45)));
    } else if (glyph == 2) { // H
        m = std::max({s(.05,0,.05,1), s(.85,0,.85,1),
                      s(.05,.5,.85,.5)});
    } else { // O: ellipse ring
        const double dx=x-.5, dy=y-.5;
        const double ring=std::sqrt(dx*dx/(.42*.42)+dy*dy/(.48*.48));
        const double distance=std::abs(ring-1.0)*.42;
        m=1.0-smooth(stroke*.72,stroke*1.28,distance);
    }
    return clamp01(m);
}




RGB render(int shot, int frame, int total, int width, int height, int px, int py) {
    const double u=(px+.5)/width, v=(py+.5)/height;
    const double t=clamp01(double(frame)/std::max(1,total-1));
    const double local=double(frame);
    const double progress=t;




    const double n0=noise(u*4.7+t*.07,v*5.1-t*.05,frame/3,41);
    const double n1=noise(u*21.0-t*.11,v*19.0+t*.09,frame/2,59);
    const double n2=noise(u*53.0+t*.17,v*49.0-t*.13,frame,73);




    // Deliberately raised base exposure; texture and scene lights add on top.
    RGB c{.105+.017*n0,.135+.020*n0,.125+.018*n0};




    const double phase=2.0*3.14159265358979323846*
                       (u*8.1+v*5.3-t*.10);
    const double waves=std::sin(phase+1.1*n1)+
                       .55*std::sin(phase*1.73-1.4*n0+t*.45);
    const double crest=smooth(.78,1.34,waves);
    const double fineCrest=smooth(.76,1.18,
        std::sin(u*61.0+v*39.0+t*.75+n1*1.8));
    const double dust=smooth(.9978,.9998,hash(px/2,py/2,frame/5,107));




    if (shot==0) {
        add(c,.04,.10,.075,crest*.17);
        add(c,.19,.15,.055,smooth(.67,.94,n0)*.09);
        add(c,.58,.63,.48,dust*.28);
        const double key=std::exp(-((u-.50)*(u-.50)/.13+
                                    (v-.58)*(v-.58)/.09));
        add(c,.06,.24,.17,key*.16);
        add(c,.10,.18,.15,fineCrest*.055);
    } else if (shot==1) {
        // Loose, unconnected strands across the top third; each gets its own
        // drifting start/end points and a narrow, visible highlight.
        for (int k=0;k<38;++k) {
            const double seed=hash(k,3,0,811);
            const double x0=seed*.98;
            const double drift=.08*std::sin(t*.7+k*1.31);
            const double y0=.015+hash(k,8,0,812)*.17;
            const double x1=std::clamp(x0+drift+
                (seed<.5?-.10:.10),0.0,1.0);
            const double y1=.12+hash(k,12,0,813)*.20;
            const double strand=capsule(u,v,x0+drift,y0,x1,y1,
                                         .0017+(k%4)*.00035);
            add(c,.025,.055,.050,strand*.72);
            add(c,.10,.19,.17,strand*.48);
        }
        const double bundle=std::exp(-std::pow((v-.09)/.075,2.0))
                           *smooth(.10,.24,n1);
        add(c,.008,.020,.019,bundle*.62);
        add(c,.035,.17,.19,(1-u)*.13);
        add(c,.52,.29,.10,std::exp(-std::pow((v-.12)/.025,2.0)
                                    -std::pow((u-.5)/.36,2.0))*.11);
        add(c,.16,.22,.19,crest*.10);
        add(c,.58,.63,.48,dust*.22);
    } else if (shot==2) {
        const double sweep=progress;
        const double beamX=.07+.86*sweep;
        const double beamY=.08+.82*sweep;
        const double perpendicular=std::abs((u-beamX)-(v-beamY))*.7071;
        const double beamWidth=.025+.095*sweep;
        const double beam=std::exp(-(perpendicular*perpendicular)/
                                   (beamWidth*beamWidth));
        const bool hit=(progress>=.14&&progress<=.20)||
                       (progress>=.60&&progress<=.66);
        add(c,.05,.19,.22,.11);
        add(c,.25,.48,.43,beam*.44);
        add(c,.90,.91,.78,beam*(hit?.88:.12));
        const double motes=smooth(.68,.96,n2)*beam;
        add(c,.75,.79,.65,motes*.35);
        const double dim=hit?1.0:.48;
        c.r*=dim; c.g*=dim; c.b*=dim;
    } else if (shot==3) {
        // Hand coordinates use normalized frame units. Four fingers are
        // separated capsules; each finger has two straight jointed segments.
        const double cx=.50, palmY=.60;
        const double radius=.04;
        const double palmX0=cx-.15, palmX1=cx+.15;
        const double palmY0=palmY-.11, palmY1=palmY+.11;
        const double dx=std::max(std::max(palmX0-u,0.0),u-palmX1);
        const double dy=std::max(std::max(palmY0-v,0.0),v-palmY1);
        const double outside=std::sqrt(dx*dx+dy*dy);
        const double inside=std::min(std::max(u-palmX0,palmY0-v),
                                     std::max(palmX0-u,v-palmY1));
        const double palm=1.0-smooth(radius*.78,radius*1.22,
                                     outside+std::max(inside,0.0));
        double digits=palm;
        const double angles[4]={4,9,14,19};
        const double fingerX[4]={.382,.459,.536,.613};
        for(int k=0;k<4;++k) {
            const double a=angles[k]*3.14159265358979323846/180.0;
            const double bx=fingerX[k], by=palmY0+.012;
            const double jointY=by-.13;
            const double tipY=jointY-.10;
            const double sign=k<2?-1.0:1.0;
            const double jx=bx+sign*.13*std::sin(a);
            const double tx=jx+sign*.10*std::sin(a);
            // Width 0.045 of frame width, giving radius 0.0225.
            digits=std::max(digits,segment(u,v,bx,by,jx,jointY,.0225));
            digits=std::max(digits,segment(u,v,jx,jointY,tx,tipY,.0225));
            // Small joint pad keeps the two-segment articulation visible.
            digits=std::max(digits,1.0-smooth(.016,.024,
                std::sqrt((u-jx)*(u-jx)+(v-jointY)*(v-jointY))));
        }
        // Thumb is wider and angled away from the lower-left palm.
        digits=std::max(digits,segment(u,v,palmX0+.015,palmY+.015,
                                       palmX0-.105,palmY+.095,.0275));
        add(c,.14,.22,.19,digits*.74);
        add(c,.40,.49,.37,digits*.26);




        const double sheet=noise(u*31+t*.13,v*59-t*.11,frame/2,127);
        const double streak=smooth(.76,.98,
            .5+.5*std::sin(u*112.0+sheet*5.0+t*.8));
        add(c,.18,.30,.28,streak*.13);
        const double bar=std::exp(-std::pow((v-.34)/.018,2.0))
                        *std::exp(-std::pow((u-.50)/.28,4.0));
        const double pulse=.35+.65*(.5+.5*std::sin(t*3.0));
        add(c,.75,.015,.008,bar*pulse*.85);
        const double strip=std::exp(-std::pow((v-.075)/.015,2.0))
                          *std::exp(-std::pow((u-.5)/.40,4.0));
        const double flicker=(std::sin(t*38.0)>-.65)?.78:.18;
        add(c,.78,.61,.34,strip*flicker*.45);
    } else if (shot==4) {
        const double surface=.48-.14*smooth(.08,.86,progress);
        const double headX=.39;
        const double headY=surface-.055;
        const double dx=(u-headX)/.055;
        const double dy=(v-headY)/.105;
        const double head=1.0-smooth(.88,1.12,dx*dx+dy*dy);


        // The crown stays dark, with a narrow strobe rim along its wet edge.
        const double crown=1.0-smooth(.88,1.12,
            std::pow((u-headX)/.051,2.0)+std::pow((v-(headY-.028))/.054,2.0));
        const double crownRim=std::exp(-std::pow(
            (std::sqrt(std::pow((u-headX)/.054,2.0)+
                       std::pow((v-(headY-.028))/.057,2.0))-1.0)/.075,2.0));
        const double shoulder=1.0-smooth(.88,1.12,
            std::pow((u-.47)/.105,2.0)+
            std::pow((v-(surface+.12))/.065,2.0));


        add(c,.008,.017,.016,head*.90);
        add(c,.006,.012,.012,crown*.72);
        add(c,.012,.023,.022,shoulder*.78);


        // A broken ring of raised, disturbed water hugs the head at the surface.
        const double ringX=(u-headX)/.084;
        const double ringY=(v-(surface-.005))/.039;
        const double ringR=std::sqrt(ringX*ringX+ringY*ringY);
        const double ringBreak=clamp01(.55+.45*std::sin(
            std::atan2(ringY,ringX)*9.0+1.2*n1));
        const double waterRing=std::exp(-std::pow((ringR-1.0)/.19,2.0))
                              *ringBreak;
        const double raisedLip=std::exp(-std::pow((ringR-.83)/.11,2.0))
                              *ringBreak;
        add(c,.035,.085,.078,waterRing*.55);
        add(c,.13,.20,.17,raisedLip*.42);


        // Sodium haze holds across the shot; one brief strobe freezes the spray.
        const double haze=std::exp(-std::pow((v-surface)/.24,2.0))
                         *(.45+.55*n0);
        add(c,.095,.047,.018,haze*.22);
        const double strobe=std::exp(-std::pow((progress-.39)/.018,2.0));
        add(c,.68,.49,.25,crownRim*strobe*.95);


        double spray=0.0;
        const int gx=int(u*33), gy=int(v*27);
        for(int oy=-1;oy<=1;++oy) for(int ox=-1;ox<=1;++ox) {
            const int ix=gx+ox, iy=gy+oy;
            const double rx=(ix+hash(ix,iy,frame,301))/33.0;
            const double ry=(iy+hash(ix,iy,frame,302))/27.0;
            const double active=hash(ix,iy,frame/2,303);
            const double side=rx-headX;
            const double arcY=surface-.018-
                .17*std::max(0.0,1.0-std::abs(side)/.24);
            const double spread=std::abs(side);
            const double length=.009+.018*hash(ix,iy,frame,304);
            const double radius=.0010+.0007*hash(ix,iy,frame,305);
            const double endX=rx+std::copysign(length*.40,side==0.0?1.0:side);
            const double endY=ry-length;
            const double streak=capsule(u,v,rx,ry,endX,endY,radius);
            const double inArc=(spread<.25&&ry<surface+.025&&
                                ry>arcY-.08);
            const double nearHead=1.0-smooth(.10,.25,spread);
            spray=std::max(spray,(active>.48&&inArc)
                ?streak*nearHead:0.0);
        }
        add(c,.78,.57,.31,spray*strobe*1.05);
        add(c,.39,.25,.11,waterRing*.12);
        add(c,.055,.075,.063,crest*.10);
    } else {
        const double reveal=smooth(.12,.48,progress);
        const double hold=smooth(.43,.64,progress);
        const double boxW=.16, boxH=.34;
        const double stroke=.030/boxW;
        double letters=0.0;
        for(int g=0;g<4;++g) {
            const double left=.14+.20*g;
            const double lx=(u-left)/boxW;
            const double ly=(v-.5+boxH*.5)/boxH;
            if(lx>=-.08&&lx<=1.08&&ly>=-.08&&ly<=1.08)
                letters=std::max(letters,titleLetter(g,lx,ly,stroke));
        }
        const double ripple=.76+.24*std::sin(u*43.0+v*16.0+t);
        add(c,.18,.33,.31,letters*reveal*(.40+.60*hold)*ripple);
        add(c,.055,.11,.105,.025);
    }




    // Subtle overall vignette, without crushing the exposure floor.
    const double vignette=1.0-.13*clamp01(
        ((u-.5)*(u-.5)*1.2+(v-.5)*(v-.5)*.8));
    c.r*=vignette; c.g*=vignette; c.b*=vignette;
    const double dither=(hash(px,py,frame,shot*37+5)-.5)*.004;
    c.r=clamp01(c.r+dither); c.g=clamp01(c.g+dither); c.b=clamp01(c.b+dither);
    return c;
}




bool parseInt(const char* s,int& out) {
    if(!s||!*s) return false;
    char* end=nullptr;
    const long value=std::strtol(s,&end,10);
    if(*end!='\0'||value<0||value>100000000) return false;
    out=int(value);
    return true;
}
} // namespace




int main(int argc,char** argv) {
    if(argc!=7) {
        std::fprintf(stderr,"Usage: render S01-S06 width height total_frames first_frame frame_count\n");
        return 2;
    }




    int shot=-1;
    const std::string_view name(argv[1]);
    if(name=="S01") shot=0;
    else if(name=="S02") shot=1;
    else if(name=="S03") shot=2;
    else if(name=="S04") shot=3;
    else if(name=="S05") shot=4;
    else if(name=="S06") shot=5;
    else {
        std::fprintf(stderr,"Unknown shot name: %s\n",argv[1]);
        return 2;
    }




    int width,height,total,first,count;
    if(!parseInt(argv[2],width)||!parseInt(argv[3],height)||
       !parseInt(argv[4],total)||!parseInt(argv[5],first)||
       !parseInt(argv[6],count)||width<=0||height<=0||total<=0||
       std::uint64_t(width)*std::uint64_t(height)>SIZE_MAX/3) {
        std::fprintf(stderr,"Invalid dimensions or frame range\n");
        return 2;
    }




    std::vector<unsigned char> pixels(std::size_t(width)*height*3);
    for(int offset=0;offset<count;++offset) {
        const int frame=first+offset;
        std::size_t i=0;
        for(int y=0;y<height;++y) {
            for(int x=0;x<width;++x) {
                const RGB c=render(shot,frame,total,width,height,x,y);
                pixels[i++]=static_cast<unsigned char>(std::lround(c.r*255.0));
                pixels[i++]=static_cast<unsigned char>(std::lround(c.g*255.0));
                pixels[i++]=static_cast<unsigned char>(std::lround(c.b*255.0));
            }
        }
        if(std::fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size()) {
            std::fprintf(stderr,"Failed to write frame to stdout\n");
            return 1;
        }
    }
    return 0;
}