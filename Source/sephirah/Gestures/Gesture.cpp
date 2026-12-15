#include "Gesture.h"
#include <algorithm>
#include <cmath>

namespace Gesture
{
namespace
{
Vec operator-(Vec a, Vec b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
Vec operator+(Vec a, Vec b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
Vec operator*(Vec a, double s) { return {a.x*s,a.y*s,a.z*s}; }
double Dot(Vec a, Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
double Length(Vec a) { return std::sqrt(Dot(a,a)); }
Vec Cross(Vec a, Vec b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
constexpr double Epsilon = 1e-9;

// Jacobi diagonalization of a real symmetric covariance matrix. Columns of V
// track the rotations. The two principal axes span the least-squares plane.
bool Plane(const SpatialPath& points, Vec center, Vec& u, Vec& v, Vec& normal)
{
    double a[3][3]{}, axes[3][3]{{1,0,0},{0,1,0},{0,0,1}};
    for (Vec point : points)
    {
        Vec d = point-center;
        double c[]{d.x,d.y,d.z};
        for (int i=0;i<3;++i)
            for (int j=0;j<3;++j) a[i][j] += c[i]*c[j];
    }
    for (int iter=0;iter<32;++iter)
    {
        int p=0,q=1;
        for (int i=0;i<3;++i)
            for (int j=i+1;j<3;++j)
                if (std::abs(a[i][j])>std::abs(a[p][q])) { p=i; q=j; }
        if (std::abs(a[p][q]) <= 1e-14*(a[0][0]+a[1][1]+a[2][2])) break;
        double angle=0.5*std::atan2(2*a[p][q],a[q][q]-a[p][p]);
        double c=std::cos(angle), s=std::sin(angle);
        auto rotate = [c,s](double& x,double& y)
        {
            double old=x;
            x=c*old-s*y;
            y=s*old+c*y;
        };
        for (int k=0;k<3;++k) rotate(a[k][p],a[k][q]);
        for (int k=0;k<3;++k) rotate(a[p][k],a[q][k]);
        for (int k=0;k<3;++k) rotate(axes[k][p],axes[k][q]);
    }
    int order[]{0,1,2};
    std::sort(order,order+3,[&](int i,int j){return a[i][i]>a[j][j];});
    if (a[order[1]][order[1]] <= Epsilon*a[order[0]][order[0]]) return false;
    auto axis=[&](int k){return Vec{axes[0][k],axes[1][k],axes[2][k]};};
    u=axis(order[0]);
    normal=axis(order[2]);
    // Fix normal sign by its largest world component so traversing backwards flips travel.
    double dominant=normal.x;
    if (std::abs(normal.y)>std::abs(dominant)) dominant=normal.y;
    if (std::abs(normal.z)>std::abs(dominant)) dominant=normal.z;
    if (dominant<0) normal=normal*(-1);
    v=Cross(normal,u);
    return true;
}
}

Features Analyze(const SpatialPath& points, double seconds, double rawCounts, const Settings& c)
{
    Features f;
    if (points.empty() || points.size()>static_cast<size_t>(c.maxPoints) ||
        !std::isfinite(seconds) || seconds<0 || !std::isfinite(rawCounts) || rawCounts<0) return f;
    SpatialPath samples;
    std::vector<double> cumulative;
    for (size_t i=0;i<points.size();++i)
    {
        Vec p=points[i];
        if (!std::isfinite(Length(p)) || Length(p)>1e12) return {};
        if (!samples.empty())
        {
            double d=Length(p-samples.back());
            if (d<=Epsilon || (d<c.minSpacing && i+1<points.size())) continue;
            f.pathLength+=d;
        }
        samples.push_back(p);
        cumulative.push_back(f.pathLength);
    }
    f.valid=true;
    f.duration=seconds;
    f.rawCounts=rawCounts;
    f.sampleCount=static_cast<int>(samples.size());
    f.endpointDistance=Length(samples.back()-samples.front());
    f.straightness=f.endpointDistance/std::max(f.pathLength,Epsilon);
    if (samples.size()<3) return f;

    // Uniform arc-length probes prevent slow portions of a loop biasing the fit.
    constexpr int intervals=Settings::fitIntervals;
    SpatialPath probes;
    Vec center{};
    size_t edge=1;
    for (int i=0;i<=intervals;++i)
    {
        double distance=f.pathLength*i/intervals;
        while (edge+1<samples.size() && cumulative[edge]<distance) ++edge;
        double t=(distance-cumulative[edge-1])/(cumulative[edge]-cumulative[edge-1]);
        Vec probe=samples[edge-1]+(samples[edge]-samples[edge-1])*t;
        probes.push_back(probe);
        center=center+probe;
    }
    center=center*(1.0/probes.size());
    Vec u,v;
    f.planeValid=Plane(probes,center,u,v,f.fittedPlaneNormal);
    if (!f.planeValid) return f;
    Point lo{},hi{};
    double residual=0;
    for (Vec p : probes)
    {
        Vec d=p-center;
        Point q{Dot(d,u),Dot(d,v)};
        if (f.projection.empty()) lo=hi=q;
        lo={std::min(lo.x,q.x),std::min(lo.y,q.y)};
        hi={std::max(hi.x,q.x),std::max(hi.y,q.y)};
        f.projection.push_back(q);
        double h=Dot(d,f.fittedPlaneNormal);
        residual+=h*h;
    }
    double width=hi.x-lo.x,height=hi.y-lo.y;
    f.fittedPlaneAspectRatio=std::max(width,height)/std::max(Epsilon,std::min(width,height));
    f.closureRatio=f.endpointDistance/std::max(Epsilon,std::hypot(width,height));
    double mean=0,m2=0,absoluteTravel=0;
    Point prev{};
    int count=0;
    for (Point& q : f.projection)
    {
        q.x-=(lo.x+hi.x)/2;
        q.y-=(lo.y+hi.y)/2;
        double radius=std::hypot(q.x,q.y);
        double delta=radius-mean;
        mean+=delta/++count;
        m2+=delta*(radius-mean);
        if (radius>Epsilon && std::hypot(prev.x,prev.y)>Epsilon)
        {
            double angle=std::atan2(prev.x*q.y-prev.y*q.x,prev.x*q.x+prev.y*q.y);
            f.signedAngularTravel+=angle;
            absoluteTravel+=std::abs(angle);
        }
        prev=q;
    }
    f.planarityError=std::sqrt(residual/count)/std::max(Epsilon,mean);
    f.radiusVariation=std::sqrt(std::max(0.0,m2/count))/std::max(Epsilon,mean);
    f.directionConsistency=std::abs(f.signedAngularTravel)/std::max(Epsilon,absoluteTravel);
    f.signedAngularTravel*=180/std::acos(-1.0);
    return f;
}

Result Recognize(const Features& f, Profile profile, const Settings& c)
{
    if (!f.valid || f.duration<=0) return {Action::None,"Missing or invalid capture"};
    if (f.duration<=c.tapTime && f.rawCounts<=c.tapRawCounts) return {Action::BasicSlash,""};
    const auto& s=profile==Profile::Strict ? c.strict : c.relaxed;
    const char* reason;
    if (f.duration<s.minTime || f.duration>s.maxTime) reason="Spin duration";
    else if (f.sampleCount<s.minSamples) reason="Too few spin samples";
    else if (f.pathLength<s.minLength) reason="Spin path too short";
    else if (!f.planeValid) reason="Degenerate plane";
    else if (f.planarityError>s.maxPlanarityError) reason="Non-planar path";
    else if (f.closureRatio>s.maxClosure) reason="Loop too open";
    else if (f.fittedPlaneAspectRatio>s.maxAspect) reason="Plane aspect ratio";
    else if (f.directionConsistency<s.minConsistency) reason="Direction reversals";
    else if (std::abs(f.signedAngularTravel)<s.minDegrees) reason="Insufficient angular travel";
    else if (f.radiusVariation>s.maxRadiusVariation) reason="Uneven radius";
    else return {Action::SpinSlash,""};
    if (f.pathLength>=c.swingLength && f.endpointDistance>=c.swingEndpoint &&
        f.straightness>=c.swingStraightness && f.duration>=c.swingMinTime &&
        f.duration<=c.swingMaxTime) return {Action::BasicSlash,""};
    return {f.pathLength>=c.swingLength ? Action::WeakFeint : Action::None,reason};
}

const char* Name(Action action)
{
    switch (action)
    {
    case Action::BasicSlash: return "BasicSlash";
    case Action::SpinSlash: return "SpinSlash";
    case Action::WeakFeint: return "WeakFeint";
    default: return "None";
    }
}
}
