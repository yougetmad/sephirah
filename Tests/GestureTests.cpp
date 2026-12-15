#include "../Source/sephirah/Gestures/Gesture.h"
#include <cmath>
#include <iostream>
#include <limits>

using namespace Gesture;

static SpatialPath Arc(double degrees, double xRadius = 60, double yRadius = 60)
{
    SpatialPath result;
    for (int i = 0; i <= 96; ++i)
    {
        const double angle = degrees * i / 96 * std::acos(-1.0) / 180;
        result.push_back({xRadius*std::cos(angle), yRadius*std::sin(angle)});
    }
    return result;
}

int main()
{
    const Settings config;
    int failures = 0;
    auto check = [&](const char* label, bool ok)
    {
        std::cout << (ok ? "PASS " : "FAIL ") << label << '\n';
        if (!ok) ++failures;
    };
    auto classify = [&](const SpatialPath& p, double duration, Profile profile = Profile::Strict)
    {
        return Recognize(Analyze(p,duration,p.size()>1 ? 100 : 0,config),profile,config).action;
    };
    check("tap inclusive limits",Recognize(Analyze({{0,0},{1,0}},0.18,18,config), Profile::Strict,config).action==Action::BasicSlash);
    check("single point click",classify({{0,0}},0.1)==Action::BasicSlash);
    check("long stationary hold",classify({{0,0}},1.0)==Action::None);
    check("straight swing",classify({{0,0},{80,0}},0.3)==Action::BasicSlash);
    check("open arc swing",classify(Arc(90),0.4)==Action::BasicSlash);
    for (double angle : {-360.0,360.0})
    {
        const auto path = Arc(angle);
        const auto f = Analyze(path,0.8,100,config);
        check(angle<0?"clockwise":"counterclockwise",classify(path,0.8)==Action::SpinSlash &&
            std::abs(f.signedAngularTravel-angle)<0.01 && f.directionConsistency>0.999 &&
            f.radiusVariation<0.001 && f.closureRatio<1e-8);
    }
    check("collinear retrace", classify({{0,0},{20,0},{0,0},{20,0},{0,0}},0.7)==Action::WeakFeint);
    const auto open = Arc(307);
    check("excessive closure ratio", Analyze(open,0.8,100,config).closureRatio>config.strict.maxClosure &&
          classify(open,0.8)==Action::WeakFeint);
    auto reversed = Arc(360);
    const auto back = Arc(-360);
    reversed.insert(reversed.end(),back.begin(),back.end());
    const auto again = Arc(360);
    reversed.insert(reversed.end(),again.begin(),again.end());
    check("direction reversals",Analyze(reversed,0.9,100,config).directionConsistency<0.4 &&
          classify(reversed,0.9)==Action::WeakFeint);
    check("irregular long stroke",classify({{0,0},{100,0},{-20,10},{30,80},{10,0}},0.8)==Action::WeakFeint);
    const auto ellipse = Arc(360,78,50);
    check("same ellipse strict",classify(ellipse,0.7)==Action::WeakFeint);
    check("same ellipse relaxed",classify(ellipse,0.7,Profile::Relaxed)==Action::SpinSlash);
    check("empty",classify({},0.1)==Action::None);
    check("zero duration",classify({{0,0}},0)==Action::None);
    check("invalid duration",classify({{0,0}},std::numeric_limits<double>::infinity())==Action::None);
    check("invalid coordinate",classify({{0,0},{NAN,0}},0.1)==Action::None);
    check("extreme coordinate",classify({{1e300,0}},0.1)==Action::None);
    const auto filtered = Analyze({{0,0},{0.01,0},{0.02,0},{5,0},{5.01,0}},0.3,100,config);
    check("density filter retains endpoint",filtered.sampleCount==3 && std::abs(filtered.pathLength-5.01)<1e-8);
    const double rad = std::acos(-1.0)/180;
    auto yawLoop = [&](double pitch, double sweep, int count, bool uneven = false)
    {
        SpatialPath points;
        for (int i=0;i<=count;++i)
        {
            double t=double(i)/count;
            double yaw=std::remainder(175+sweep*(uneven?t*t:t),360.0)*rad;
            double r=config.radiusCm*std::cos(pitch*rad);
            points.push_back({1200+r*std::cos(yaw),-400+r*std::sin(yaw),75+config.radiusCm*std::sin(pitch*rad)});
        }
        return points;
    };
    for (double pitch : {-70.,0.,45.,80.})
        for (double sweep : {-360.,360.})
        {
            auto points=yawLoop(pitch,sweep,48);
            auto f=Analyze(points,0.8,450,config);
            std::cout << "pitch " << pitch << " sweep " << sweep << " ";
            check("wrapped yaw and signed travel",classify(points,0.8)==Action::SpinSlash &&
                std::abs(f.signedAngularTravel-sweep)<0.01 && f.fittedPlaneNormal.z>0.999);
        }
    for (int density : {16,42,180,600})
        check("irregular time sampling",classify(yawLoop(15,360,density,true),0.8)==Action::SpinSlash);
    auto tilted=Arc(360);
    for (auto& q : tilted)
    {
        q.z=q.y*std::sin(87*rad);
        q.y*=std::cos(87*rad);
    }
    check("edge-on circle (screen aspect > 19)",classify(tilted,0.8)==Action::SpinSlash);
    auto wavy=yawLoop(0,360,96);
    for (size_t i=0;i<wavy.size();++i)
    {
        double pitch=0.55*std::sin(6*std::acos(-1.0)*i/96);
        wavy[i].x=1200+(wavy[i].x-1200)*std::cos(pitch);
        wavy[i].y=-400+(wavy[i].y+400)*std::cos(pitch);
        wavy[i].z=75+100*std::sin(pitch);
    }
    check("nonplanar spherical loop",Analyze(wavy,0.8,300,config).planarityError>config.relaxed.maxPlanarityError &&
        classify(wavy,0.8,Profile::Relaxed)==Action::WeakFeint);
    check("partial horizontal circle relaxed",classify(yawLoop(60,270,48),0.8,Profile::Relaxed)!=Action::SpinSlash);
    check("infinite position",classify({{0,0,INFINITY}},0.1)==Action::None);
    check("invalid raw input",!Analyze(tilted,0.8,NAN,config).valid);
    check("sample budget",!Analyze(SpatialPath(config.maxPoints+1),0.8,10,config).valid);
    auto rippled=yawLoop(0,360,96);
    for (size_t i=0;i<rippled.size();++i)
    {
        double yaw=2*std::acos(-1.)*i/96;
        double pitch=0.16*std::sin(3*yaw);
        rippled[i]={100*std::cos(pitch)*std::cos(yaw),100*std::cos(pitch)*std::sin(yaw),100*std::sin(pitch)};
    }
    check("spherical ripple strict", classify(rippled,0.8)==Action::WeakFeint);
    check("same spherical ripple relaxed", classify(rippled,0.8,Profile::Relaxed)==Action::SpinSlash);
    auto retrace=yawLoop(20,160,40);
    auto reverse=retrace;
    retrace.insert(retrace.end(),reverse.rbegin(),reverse.rend());
    check("horizontal retrace on sphere",classify(retrace,0.8,Profile::Relaxed)==Action::WeakFeint);
    // Only one strict gate may fail. Relaxing that gate alone must suffice.
    auto boundary = [&](const char* label, const SpatialPath& path, double seconds, auto field)
    {
        auto f=Analyze(path,seconds,500,config);
        Settings one=config;
        one.strict.*field=config.relaxed.*field;
        std::cout << "t=" << seconds << " n=" << f.sampleCount << " len=" << f.pathLength
            << " turn=" << f.signedAngularTravel << " close=" << f.closureRatio
            << " dir=" << f.directionConsistency << " cv=" << f.radiusVariation
            << " aspect=" << f.fittedPlaneAspectRatio << " err=" << f.planarityError << " ";
        check(label,Recognize(f,Profile::Strict,config).action!=Action::SpinSlash &&
            Recognize(f,Profile::Relaxed,config).action==Action::SpinSlash &&
            Recognize(f,Profile::Strict,one).action==Action::SpinSlash);
    };
    boundary("slow",Arc(360),1.5,&SpinLimits::maxTime);
    boundary("fast",Arc(360),.27,&SpinLimits::minTime);
    boundary("short",Arc(360,7.2,7.2),.8,&SpinLimits::minLength);
    boundary("few points",yawLoop(0,360,8),.8,&SpinLimits::minSamples);
    boundary("ripple",rippled,.8,&SpinLimits::maxPlanarityError);
    boundary("aspect",Arc(360,72,50),.8,&SpinLimits::maxAspect);
    auto folded=Arc(360);
    folded.insert(folded.begin()+49,folded[36]);
    boundary("reversal",folded,.8,&SpinLimits::minConsistency);
    auto uneven=Arc(360);
    for (size_t i=0;i<uneven.size();++i)
    {
        double scale=1+.27*std::cos(8*std::acos(-1.)*i/96);
        uneven[i].x*=scale;
        uneven[i].y*=scale;
    }
    boundary("radius",uneven,.8,&SpinLimits::maxRadiusVariation);
    // An ordinary circular arc couples endpoint distance and angle. Pull
    // both tips inward for travel, or shorten just one tip for closure.
    auto tips=Arc(302);
    for (int i=0;i<6;++i)
        for (int j : {i,96-i})
        {
            tips[j].x*=.54+.076*i;
            tips[j].y*=.54+.076*i;
        }
    boundary("turn",tips,.8,&SpinLimits::minDegrees);
    auto gap=Arc(360);
    gap.back().x=16;
    boundary("closure",gap,.8,&SpinLimits::maxClosure);
    for (double pitch : {0.,45.,75.,85.,87.,90.})
    {
        auto path=yawLoop(pitch,360,96);
        std::cout << "pitch=" << pitch << " length=" << Analyze(path,.8,500,config).pathLength << " ";
        check("pitch limit",(classify(path,.8)==Action::SpinSlash)==(pitch<=85));
    }
    for (int fps : {5,15,30,60,120,240})
    {
        auto path=yawLoop(0,360,fps*4/5);
        std::cout << "fps=" << fps << " ";
        check("0.8s camera sampling",(classify(path,.8)==Action::SpinSlash)==(fps>=15));
    }
    // Hypothetical effective degrees/count, not a hardware measurement.
    for (double dpi : {400.,800.,1600.})
    {
        double gain=360/dpi;
        auto action=[&](double g){return Recognize(Analyze(yawLoop(0,dpi*g,48),.8,dpi,config),
            Profile::Strict,config).action;};
        check("one inch calibrated vs half gain",action(gain)==Action::SpinSlash &&
            action(gain*.5)!=Action::SpinSlash);
    }
    check("tiny non-tap",classify({{0,0},{1,1}},1e-6)==Action::None);
    check("overlong hold",classify(Arc(360),86400,Profile::Relaxed)==Action::WeakFeint);
    check("sample budget inclusive",Analyze(SpatialPath(config.maxPoints),.8,0,config).valid);
    return failures ? 1 : 0;
}
