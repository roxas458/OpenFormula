#pragma once

#include "track.hpp"
#include <array>
#include <numbers>

namespace of {

constexpr float pi = std::numbers::pi_v<float>;
constexpr float clamp(float v,float lo,float hi) { return std::clamp(v,lo,hi); }
inline float angle(float a) { return std::remainder(a,2*pi); }

struct Controls {
    float throttle{}, brake{}, steer{};
    bool analog{}, boost{}, manualGear{}, shiftUp{}, shiftDown{};
};

struct Wheel {
    float load=1, temp=90, wear=0, grip=1, contactGrip=1, discTemp=250;
    float travel=0, velocity=0, hub=0, hubV=0, suspDamage=0;
};

struct Vehicle {
    float x{}, y{}, z{}, heading{}, pitch{}, speed{}, steer{}, yawRate{}, lateralSlip{};
    float s{}, d{}, total{}, longG{}, latG{}, loadTransfer{}, slip{}, locked{};
    float fuel=20, rpm=4200, ers=1, turbo=0, engineTemp=90, gearTemp=85;
    float engineDamage=0, gearDamage=0, iceKW=0, electricKW=0, shiftTimer=0;
    float tyreTemp=90, wear=0, brakeTemp=250, rideHeight=.065f, suspensionDamage=0;
    float reverseHold{}, impact{};
    int gear=1;
    std::size_t segment{};
    std::array<Wheel,4> wheels{};
};

struct Aero { float front{},rear{},balance=.45f; };

inline Aero aeroState(const Vehicle& c) {
    const float floor=clamp(1-std::abs(c.rideHeight-.045f)*7,.55f,1)
        *clamp(c.rideHeight/.025f,.4f,1);
    const float q=.5f*1.225f*c.speed*c.speed;
    Aero a{q*.85f*(1+floor),q*1.05f*(1+floor)};
    if(a.front+a.rear>0) a.balance=a.front/(a.front+a.rear);
    return a;
}

inline float tyreCapacity(const Vehicle& c) {
    float grip=0,load=0;
    for(const auto& w:c.wheels) {
        grip+=std::pow(clamp(w.load,.2f,4),.88f)*clamp(1-std::abs(w.temp-90)*.004f,.65f,1)
            *(1-.25f*w.wear)*w.contactGrip*(w.suspDamage>=.995f?.02f:1.f);
        load+=w.load;
    }
    return grip/std::max(1.f,load);
}

// Single-player dry baseline of the browser hybrid powertrain, in kW and kJ.
inline float powertrain(Vehicle& c,const Controls& in,float dt) {
    const float v=std::abs(c.speed),rpm=clamp(c.rpm,4000,12500);
    c.turbo=std::lerp(c.turbo,in.throttle*clamp((rpm-4000)/4000,0,1),1-std::exp(-dt*3));
    const float torque=clamp(410-.000006f*(rpm-9500)*(rpm-9500),180,410)*(.65f+.35f*c.turbo);
    const float thermal=clamp(1-std::max(0.f,c.engineTemp-115)/65,.35f,1);
    c.iceKW=c.engineDamage>=.98f?0:std::min(400.f,torque*rpm*pi/30000)*thermal*(1-.3f*c.engineDamage);
    const float request=in.throttle>.15f&&in.brake<.1f&&c.fuel>0?(in.boost?350.f:180.f):0;
    const float deploy=std::min(request,c.ers*4000*.94f/std::max(dt,.001f));
    const float regen=std::min(in.brake>.1f?std::min(350.f,in.brake*v*9):
        in.throttle<.1f?std::min(100.f,v*2):0.f,(1-c.ers)*4000/.85f/std::max(dt,.001f));
    c.ers=clamp(c.ers+(regen*.85f-deploy/.94f)*dt/4000,0,1);
    c.electricKW=deploy-regen;
    c.engineTemp=clamp(c.engineTemp+(in.throttle*c.iceKW*.018f-(c.engineTemp-85)*(.025f+v*.0015f))*dt,65,160);
    c.gearTemp=clamp(c.gearTemp+(in.throttle*4-(c.gearTemp-80)*(.035f+v*.001f))*dt,65,180);
    c.gearDamage=clamp(c.gearDamage+dt*(.000012f*in.throttle+std::max(0.f,c.gearTemp-125)*.00003f),0,1);
    c.engineDamage=clamp(c.engineDamage+dt*(.00001f*in.throttle+(c.engineTemp>145?.002f:0)),0,1);
    c.shiftTimer=std::max(0.f,c.shiftTimer-dt);
    return c.fuel>0&&c.engineDamage<.98f&&c.gearDamage<.98f
        ?(c.iceKW+deploy)*(1-.7f*c.gearDamage)*1000/(800+c.fuel)*(c.shiftTimer>0?.25f:1):0;
}

inline void gearbox(Vehicle& c,const Controls& in,float dt) {
    constexpr std::array<float,9> ratios={0,23,33,43,53,63,73,83,130};
    if(c.speed<-.3f) { c.gear=-1; c.rpm=5000-c.speed*300; return; }
    int g=std::max(1,c.gear);
    if(in.manualGear) {
        if(in.shiftUp) g=std::min(8,g+1);
        if(in.shiftDown) g=std::max(1,g-1);
    } else {
        while(g<8&&c.speed>ratios[g]) ++g;
        while(g>1&&c.speed<ratios[g-1]-3) --g;
    }
    if(g!=c.gear&&c.gear>0) c.shiftTimer=.055f;
    c.gear=g;
    const float lo=g==1?0:ratios[g-1]-6;
    float rpm=5600+clamp((c.speed-lo)/(ratios[g]-lo),0,1)*6700;
    if(c.speed<6) rpm=4200+std::max(0.f,c.speed)*500+in.throttle*2600;
    c.rpm=std::lerp(c.rpm,rpm,1-std::exp(-dt*15));
}

inline void integrateYaw(Vehicle& c,float curvature,float available,float dt) {
    const float mass=800+c.fuel,inertia=mass*2.35f,target=-c.speed*curvature;
    const float moment=clamp((target-c.yawRate)*inertia*5,-mass*available*1.6f,mass*available*1.6f);
    c.yawRate=clamp(c.yawRate+moment/inertia*dt,-2.8f,2.8f);
    if(std::abs(c.speed)<1) c.yawRate*=std::exp(-dt*8);
    c.heading=angle(c.heading+c.yawRate*dt);
}

inline void updateWheels(Vehicle& c,const Controls& in,float dt) {
    const auto aero=aeroState(c);
    float prior[4];
    for(int i=0;i<4;++i) prior[i]=c.wheels[i].travel;
    const float v=std::abs(c.speed),lng=clamp(c.longG,-4,4),lat=clamp(c.latG,-5,5);
    c.tyreTemp=c.wear=c.brakeTemp=0;
    float travel=0,damage=0;
    for(int i=0;i<4;++i) {
        auto& w=c.wheels[i];
        const bool front=i<2,left=i%2==0;
        w.load=clamp(1+(front?-lng:lng)*.12f+(left?lat:-lat)*.09f+
            (front?aero.front:aero.rear)/(800*9.81f/2),.2f,4);
        const float target=clamp((w.load-1)*.018f,-.025f,.045f);
        const int steps=std::max(1,int(std::ceil(dt/.004f)));
        const float h=dt/steps,sprung=(800+c.fuel-4*18)/4,k=42000*(1-.45f*w.suspDamage),
            damper=3200*(1-.5f*w.suspDamage),arb=9000*(prior[i]-prior[i^1]);
        for(int j=0;j<steps;++j) {
            const float force=k*(target+w.hub-w.travel)-damper*(w.velocity-w.hubV)-arb;
            w.velocity+=force/sprung*h;
            w.hubV+=(-force-180000*w.hub-1800*w.hubV)/18*h;
            w.hub=clamp(w.hub+w.hubV*h,-.025f,.025f);
            w.travel+=w.velocity*h;
            if(w.travel>.05f||w.travel<-.035f) {
                w.suspDamage=clamp(w.suspDamage+std::abs(w.velocity)*h*.04f,0,1);
                w.travel=clamp(w.travel,-.035f,.05f);w.velocity*=-.15f;
            }
        }
        w.contactGrip=clamp(1-std::abs(w.travel*1.2f)*1.5f,.75f,1)*(1-.25f*w.suspDamage);
        const float slip=clamp(c.slip+(front?in.brake*std::max(0.f,.7f-w.load):
            in.throttle*std::max(0.f,.8f-w.load)),0,1.5f);
        const float ratio=clamp(c.locked*(front?1.f:.65f)+(front?0:in.throttle*std::max(0.f,.9f-w.load)),0,1);
        w.grip=clamp(1-std::abs(w.temp-90)*.004f,.65f,1)*(1-.25f*w.wear);
        w.discTemp=clamp(w.discTemp+(in.brake*v*(front?6:4)*(1-.2f*ratio)-(w.discTemp-25)*(.08f+v*.001f))*dt,25,1100);
        w.temp=clamp(w.temp+(v*.12f*w.load+slip*18+ratio*25-(w.temp-25)*.12f)*dt,25,150);
        w.wear=clamp(w.wear+v*dt/25000*(1+slip+std::max(0.f,w.temp-100)/50),0,1);
        c.tyreTemp+=w.temp/4;c.wear+=w.wear/4;c.brakeTemp+=w.discTemp/4;
        travel+=w.travel/4;damage+=w.suspDamage/4;
    }
    c.rideHeight=std::max(.012f,.065f-travel);
    c.suspensionDamage=std::max(c.suspensionDamage,damage);
    c.fuel=std::max(0.f,c.fuel-dt*(.003f+.045f*in.throttle));
}

inline Vehicle spawn(const Track& track,float s=0) {
    Vehicle c;
    const auto p=track.at(s);
    c.x=p.x;c.y=p.y;c.z=p.z;c.s=p.s;c.segment=p.segment;
    c.heading=std::atan2(p.tx,p.tz);c.pitch=std::atan(p.slope);
    return c;
}

inline void constrain(Vehicle& c,const Track& track) {
    auto p=track.project(c.x,c.z,c.segment);
    const float limit=track.halfWidth()-1.05f;
    if(std::abs(p.d)>limit) {
        const float side=p.d>=0?1.f:-1.f,nx=p.rx*side,nz=p.rz*side;
        const float over=std::abs(p.d)-limit;
        c.x-=nx*over;c.z-=nz*over;
        const float vn=c.speed*(std::sin(c.heading)*nx+std::cos(c.heading)*nz);
        if(vn>.2f) {
            c.speed*=clamp(1-.016f*vn-(vn>6?.12f:0),.3f,1);
            float tangent=std::atan2(p.tx,p.tz);
            if(std::cos(angle(c.heading-tangent))<0) tangent+=pi;
            c.heading=angle(c.heading+angle(tangent-c.heading)*clamp(.25f+vn*.04f,0,.8f));
            if(vn>3) c.impact=vn;
        }
        p.d=side*limit;
    }
    float ds=p.s-c.s;
    if(ds>track.length()/2) ds-=track.length();
    else if(ds<-track.length()/2) ds+=track.length();
    c.total+=ds;c.s=p.s;c.d=p.d;c.segment=p.segment;c.y=p.y;
    c.pitch=std::atan(p.slope*std::cos(angle(c.heading-std::atan2(p.tx,p.tz))));
}

// Driving physics adapted from Web stepPlayer. Road boundaries are used until
// the web runoff, kerbs and physical walls are migrated. No AI/wake/weather.
inline void step(Vehicle& c,const Track& track,Controls in,float dt) {
    if(dt<=0) return;
    in.throttle=clamp(in.throttle,0,1);in.brake=clamp(in.brake,0,1);in.steer=clamp(in.steer,-1,1);
    if(in.brake>.1f) in.throttle=0;
    c.impact=0;
    const auto at=track.at(c.s);
    const float v=c.speed,av=std::abs(v);
    if(in.brake>.5f&&!in.throttle&&v<=.2f) c.reverseHold+=dt;
    else c.reverseHold=0;
    const bool reverseDrive=c.reverseHold>.35f;
    Controls engineInput=in;
    if(reverseDrive) {engineInput.throttle=in.brake;engineInput.brake=0;}
    const float grip=(1-.06f*(1-std::exp(-c.d*c.d/4)))*(1-.18f*c.wear)*
        clamp(1-std::abs(c.tyreTemp-90)*.003f,.75f,1)*(1-.15f*c.suspensionDamage)*tyreCapacity(c);
    const auto aero=aeroState(c);
    const float latMax=(22+1.65f*(aero.front+aero.rear)/(800+c.fuel))*grip;
    const float kmax=std::min(.11f,1.1f*latMax/std::max(v*v,1.f));
    const float power=powertrain(c,engineInput,dt);
    const float traction=(14+.0015f*v*v)*grip;
    const float accel=in.throttle*std::min(traction,power/std::max(av,8.f));
    const float wheelspin=clamp((in.throttle*power/std::max(av,8.f)-traction)/std::max(1.f,traction),0,1)*clamp(1-av/45,0,1);
    const float slope=at.slope*std::cos(angle(c.heading-std::atan2(at.tx,at.tz)));
    float nv=v+(accel-9.81f*slope*.6f)*dt;
    const float demand=engineInput.brake*(17+.004f*av*av)*grip;
    const float brakeLimit=(15+.003f*av*av)*grip;
    c.locked=av>8?clamp((demand-brakeLimit)/std::max(1.f,brakeLimit),0,1):0;
    const float drag=(av>.3f||!in.throttle)?(.00115f*v*v+.25f):0;
    const float resist=(std::min(demand,brakeLimit)*(1-.25f*c.locked)*clamp(1-std::max(0.f,c.brakeTemp-750)/900,.65f,1)+drag)*dt;
    nv=nv>0?std::max(0.f,nv-resist):std::min(0.f,nv+resist);
    // Hold the brake briefly at a stop to select reverse; releasing stops drive.
    if(reverseDrive) nv=std::min(0.f,nv)-std::min(6*engineInput.throttle,power/std::max(av,8.f))*dt;
    c.speed=clamp(nv,-9,105);
    const float rate=in.analog?11.f:in.steer==0||in.steer*c.steer<0?8.f:4.2f;
    c.steer+=clamp(in.steer-c.steer,-rate*dt,rate*dt);
    c.loadTransfer=std::lerp(c.loadTransfer,clamp((c.speed-v)/dt/9.81f,-4,4),1-std::exp(-dt*8));
    float k=c.steer*kmax*clamp(1-.035f*std::abs(c.loadTransfer),.8f,1);
    const float latDemand=c.speed*c.speed*std::abs(k);
    const float usage=clamp(std::max(accel,std::min(demand,brakeLimit))/std::max(1.f,brakeLimit),0,.98f);
    const float available=std::max(.1f,latMax*std::sqrt(1-usage*usage)*(1-.45f*c.locked));
    float slip=std::max(c.locked,wheelspin*.65f);
    const float balance=clamp((aero.balance-.45f)*2+((c.wheels[0].grip+c.wheels[1].grip)-(c.wheels[2].grip+c.wheels[3].grip))*.3f+in.throttle*.08f-c.locked*.15f,-.4f,.4f);
    const float excess=std::max(0.f,latDemand-available);
    if(excess>0) { k*=available/std::max(latDemand,.1f)*(1+balance*.65f);slip=std::max(slip,clamp(excess/available,0,1)); }
    c.lateralSlip=std::lerp(c.lateralSlip,clamp((in.steer>0?1.f:in.steer<0?-1.f:0.f)*excess/std::max(10.f,av*av)*4,-.22f,.22f),1-std::exp(-dt*5));
    c.slip=std::lerp(c.slip,clamp(slip,0,1),std::min(1.f,dt*14));
    integrateYaw(c,k,available,dt);
    c.x+=std::sin(c.heading+c.lateralSlip)*c.speed*dt;
    c.z+=std::cos(c.heading+c.lateralSlip)*c.speed*dt;
    c.latG=std::lerp(c.latG,c.speed*c.speed*k/9.81f,std::min(1.f,dt*8));
    c.longG=std::lerp(c.longG,(c.speed-v)/dt/9.81f,std::min(1.f,dt*6));
    constrain(c,track);
    gearbox(c,in,dt);
    updateWheels(c,engineInput,dt);
}

class FixedClock {
public:
    static constexpr double period=1.0/120.0;
    template<class F> void advance(double elapsed,F&& tick) {
        remainder_+=std::clamp(elapsed,0.0,.25);
        while(remainder_+1e-12>=period) {
            tick(float(period));remainder_-=period;
        }
        remainder_=std::max(0.0,remainder_);
    }
    float alpha() const { return float(remainder_/period); }
    void reset(){remainder_=0;}
private:
    double remainder_{};
};

inline Vehicle interpolate(const Vehicle& a,const Vehicle& b,float alpha) {
    Vehicle c=b;
    c.x=std::lerp(a.x,b.x,alpha);c.y=std::lerp(a.y,b.y,alpha);c.z=std::lerp(a.z,b.z,alpha);
    c.heading=angle(a.heading+angle(b.heading-a.heading)*alpha);
    c.pitch=std::lerp(a.pitch,b.pitch,alpha);
    return c;
}
}
