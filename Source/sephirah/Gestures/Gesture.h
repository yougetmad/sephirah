#pragma once
#include <vector>

namespace Gesture
{
struct Point { double x = 0, y = 0; };
struct Vec { double x = 0, y = 0, z = 0; };
using Path = std::vector<Point>;
using SpatialPath = std::vector<Vec>;
enum class Action { None, BasicSlash, SpinSlash, WeakFeint };
enum class Profile { Strict, Relaxed };

struct SpinLimits
{
    double minTime, maxTime, minLength, minDegrees, maxClosure;
    double minConsistency, maxRadiusVariation, maxAspect, maxPlanarityError;
    int minSamples;
};

struct Settings
{
    // Horizontal loops shrink by cos(pitch). Never extrapolate missing views.
    static constexpr float minPitch = -70.f, maxPitch = 80.f;
    static constexpr int fitIntervals = 128;
    double radiusCm = 100, minSpacing = 0.25;
    int maxPoints = 8192;
    double tapTime = 0.18, tapRawCounts = 18;
    double swingLength = 12, swingEndpoint = 9, swingStraightness = 0.68;
    double swingMinTime = 0.05, swingMaxTime = 0.90;
    SpinLimits strict{0.30,1.35,50,320,0.22,0.88,0.15,1.35,0.08,10};
    SpinLimits relaxed{0.25,1.60,40,300,0.32,0.75,0.28,1.65,0.16,8};
};
struct Features
{
    bool valid = false, planeValid = false;
    int sampleCount = 0;
    double duration = 0, rawCounts = 0, pathLength = 0, endpointDistance = 0;
    double straightness = 0, closureRatio = 0, fittedPlaneAspectRatio = 0;
    Vec fittedPlaneNormal;
    double planarityError = 0, signedAngularTravel = 0, directionConsistency = 0, radiusVariation = 0;
    Path projection;
};
struct Result { Action action = Action::None; const char* reason = ""; };
Features Analyze(const SpatialPath& points, double seconds, double rawCounts, const Settings& config);
Result Recognize(const Features& f, Profile profile, const Settings& config);
const char* Name(Action action);
}
