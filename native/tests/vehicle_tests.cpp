#include "vehicle.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
int checks=0;
void check(bool pass,const char* what) {
    ++checks;
    if(!pass) {std::cerr<<"FAIL: "<<what<<'\n';std::exit(1);}
}
bool near(float a,float b,float tol=.001f){return std::abs(a-b)<=tol;}
constexpr float dt=float(of::FixedClock::period);

constexpr of::TrackPoint square[]={
    {0,0,0,1,0},{0,0,-1000,1,0},{-1000,0,-1000,0,-1},{-1000,0,0,-1,0}
};
constexpr of::Circuit testCircuit={"test",4000,8,square};

void circuits(){
    std::size_t points=0;
    for(const auto& circuit:of::circuits) {
        points+=circuit.points.size();
        of::Track t(circuit);
        check(std::abs(t.length()-circuit.length)/circuit.length<.025f,"imported circuit length");
        auto c=of::spawn(t);
        check(std::isfinite(c.heading)&&near(c.x,circuit.points[0].x),"finite start pose");
        for(std::size_t i=0;i<circuit.points.size();i+=7) {
            const auto p=circuit.points[i];
            auto projected=t.project(p.x,p.z,i);
            check(std::hypot(projected.x-p.x,projected.z-p.z)<.01f,"centreline projection");
            check(near(projected.y,p.y,.01f),"track elevation");
            check(std::abs(projected.d)<.01f,"zero offset at centreline");
        }
        check(near(t.at(-1).x,t.at(t.length()-1).x,.01f),"negative distance wraps");
        // Exercise realistic input/edge contacts for every circuit.
        for(int tick=0;tick<4800;++tick) {
            of::Controls in{tick%650<500?1.f:0.f,tick%650>=500?1.f:0.f,std::sin(tick*.002f)};
            of::step(c,t,in,dt);
            check(std::isfinite(c.x)&&std::isfinite(c.y)&&std::isfinite(c.z)&&std::isfinite(c.heading)&&
                  std::isfinite(c.speed)&&std::isfinite(c.total),"finite driving state");
            check(std::abs(c.d)<=t.halfWidth()-1.05f+.002f,"road limit enforced");
            auto projected=t.project(c.x,c.z,c.segment);
            check(std::abs(projected.d)<=t.halfWidth()-1.05f+.3f,"actual road position bounded");
            check(c.ers>=0&&c.ers<=1&&c.speed>=-9&&c.speed<=105,"energy and speed bounds");
            for(auto& wheel:c.wheels) check(std::isfinite(wheel.travel)&&wheel.wear>=0&&wheel.wear<=1&&
                wheel.temp>=25&&wheel.temp<=150,"finite tyre state");
        }
    }
    check(std::size(of::circuits)==10&&points==17784,"all original circuits preserved");
}
void driving(){
    of::Track t(testCircuit);
    auto c=of::spawn(t,50);
    for(int i=0;i<600;++i)of::step(c,t,{1,0,0},dt);
    check(c.speed>35&&c.speed<85,"acceleration");
    check(c.gear>=3,"automatic shifting");
    check(c.z<-100&&std::abs(c.x)<.01f,"car drives along track");
    check(c.fuel<20&&c.ers<1,"fuel and ERS consumption");
    const float speed=c.speed,energy=c.ers;
    for(int i=0;i<120;++i)of::step(c,t,{0,1,0},dt);
    check(c.speed<speed-8&&c.speed>=0,"brakes decelerate");
    check(c.ers>energy,"braking regenerates energy");
    for(int i=0;i<1000;++i)of::step(c,t,{0,1,0},dt);
    check(c.speed<-.3f&&c.gear==-1,"deliberate reverse");
    c=of::spawn(t,50);c.fuel=0;
    for(int i=0;i<120;++i)of::step(c,t,{0,1,0},dt);
    check(near(c.speed,0),"no reverse propulsion without fuel");
    c=of::spawn(t,50);
    c.speed=30;const float heading=c.heading;
    for(int i=0;i<20;++i) of::step(c,t,{0,0,1},dt);
    check(of::angle(c.heading-heading)<-.001f&&c.x>0,"right steering orientation");
    c=of::spawn(t,50);c.heading=of::pi/2;c.x=t.halfWidth()+1;c.speed=30;
    of::constrain(c,t);
    check(c.impact>3&&c.speed<30&&std::abs(c.d)<=t.halfWidth()-1.05f,"impact slows and pushes car into track");
    c=of::spawn(t,t.length()-.1f);c.x=0;c.z=-.2f;c.s=t.length()-.1f;c.segment=3;
    of::constrain(c,t);
    check(std::abs(c.total)<2,"seam progress unwrapped");
}
void models(){
    of::Vehicle a,b;
    a.speed=40;b.speed=80;
    check(near(of::aeroState(b).front,4*of::aeroState(a).front,.01f),"quadratic downforce");
    b.rideHeight=.01f;
    check(of::aeroState(b).front<4*of::aeroState(a).front,"floor stalls near ground");
    a.speed=70;a.rpm=10000;a.ers=.5f;
    of::Controls boost{1,0,0};boost.boost=true;
    const float power=of::powertrain(a,boost,dt);
    check(power>0&&a.ers<.5f&&a.electricKW<=350,"hybrid deployment");
    // Reference values evaluated from the existing index.html powertrain()
    // at v=70, rpm=10000, fuel=20, ERS=.5 and boost on for one 120 Hz tick.
    check(near(power,770.431416f,.01f)&&near(a.iceKW,281.753806f,.01f)&&
          near(a.ers,.499224291f,.000001f),"web powertrain numeric parity");
    a.fuel=0;
    check(of::powertrain(a,boost,dt)==0,"no fuel no forward power");
    a=of::Vehicle{};a.speed=65;a.longG=-2;a.latG=2;
    const float before=of::tyreCapacity(a);
    for(int i=0;i<120;++i)of::updateWheels(a,{0,1,0},dt);
    check(a.wheels[0].load>a.wheels[2].load,"braking transfers load forward");
    check(a.wheels[0].wear>0&&of::tyreCapacity(a)<before,"tyre degradation");
    a=of::Vehicle{};a.speed=50;
    of::integrateYaw(a,.01f,20,dt);
    check(a.yawRate<0&&a.yawRate>-.5f,"progressive yaw");
    for(int i=0;i<240;++i)of::integrateYaw(a,.01f,20,dt);
    check(near(a.yawRate,-.5f,.01f),"yaw converges to target");
    a=of::Vehicle{};a.speed=50;
    of::Controls shift{};shift.manualGear=true;shift.shiftUp=true;
    of::gearbox(a,shift,dt);
    check(a.gear==2&&a.shiftTimer>0,"manual upshift and torque interruption");
    shift.shiftUp=false;shift.shiftDown=true;
    of::gearbox(a,shift,dt);check(a.gear==1,"manual downshift");
}
void fixedClock(){
    of::Track t(testCircuit);
    auto a=of::spawn(t,50),b=a;
    of::FixedClock ac,bc;
    int na=0,nb=0;
    for(int i=0;i<60;++i)ac.advance(1./30,[&](float d){++na;of::step(a,t,{1,0,0},d);});
    for(int i=0;i<288;++i)bc.advance(1./144,[&](float d){++nb;of::step(b,t,{1,0,0},d);});
    check(na==240&&nb==240,"fixed steps at different render rates");
    check(near(a.x,b.x)&&near(a.z,b.z)&&near(a.speed,b.speed)&&near(a.ers,b.ers),"frame rate independence");
    int n=0;ac.advance(2,[&](float){++n;});check(n==30,"bounded catch-up");
    ac.reset();check(ac.alpha()==0,"clock reset");
    a.heading=3.13f;b.heading=-3.13f;
    check(std::abs(of::interpolate(a,b,.5f).heading)>3,"shortest angular interpolation");
}
}
int main(){models();driving();fixedClock();circuits();std::cout<<"Passed "<<checks<<" checks across 10 circuits\n";}
