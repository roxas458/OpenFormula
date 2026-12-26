#pragma once

#include "circuits.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace of {

struct TrackSample {
    float x{}, y{}, z{};
    float tx{}, tz{}, rx{}, rz{};
    float s{}, d{}, slope{};
    std::size_t segment{};
};

// Track positions are expressed in metres. The exported web samples already
// contain the elevation and side vectors; no new circuit is generated here.
class Track {
public:
    explicit Track(const Circuit& circuit) : circuit_(&circuit) {
        distances_.resize(circuit.points.size() + 1);
        for (std::size_t i = 0; i < circuit.points.size(); ++i) {
            const auto& a = circuit.points[i];
            const auto& b = circuit.points[(i + 1) % circuit.points.size()];
            distances_[i + 1] = distances_[i] + std::hypot(b.x-a.x, b.z-a.z);
        }
    }

    float length() const { return distances_.back(); }
    float halfWidth() const { return circuit_->halfWidth; }

    TrackSample at(float s) const {
        s = std::fmod(s, length());
        if (s < 0) s += length();
        auto i = std::size_t(std::upper_bound(distances_.begin(), distances_.end(), s)
                             - distances_.begin() - 1);
        i = std::min(i, circuit_->points.size()-1);
        const float span = distances_[i+1]-distances_[i];
        return sample(i, span > 0 ? (s-distances_[i])/span : 0);
    }

    // Restrict searches to the previous segment neighbourhood. This prevents
    // snapping to another nearby section (including bridges at intersections).
    TrackSample project(float x, float z, std::size_t hint) const {
        const auto n = circuit_->points.size();
        const auto radius = std::min<std::size_t>(16, (n-1)/2);
        TrackSample best{};
        float score = std::numeric_limits<float>::max();
        for (int offset = -int(radius); offset <= int(radius); ++offset) {
            const auto i = std::size_t((static_cast<long long>(hint%n) + static_cast<long long>(n) + offset) % static_cast<long long>(n));
            const auto& a = circuit_->points[i];
            const auto& b = circuit_->points[(i+1)%n];
            const float dx=b.x-a.x, dz=b.z-a.z, den=dx*dx+dz*dz;
            if (den < 1e-8f) continue;
            const float t=std::clamp(((x-a.x)*dx+(z-a.z)*dz)/den,0.f,1.f);
            auto p=sample(i,t);
            const float ex=x-p.x, ez=z-p.z;
            const float error=ex*ex+ez*ez;
            if (error < score) {
                score=error;
                p.d=ex*p.rx+ez*p.rz;
                best=p;
            }
        }
        return best;
    }

private:
    const Circuit* circuit_;
    std::vector<float> distances_;

    TrackSample sample(std::size_t i, float t) const {
        const auto& a=circuit_->points[i];
        const auto& b=circuit_->points[(i+1)%circuit_->points.size()];
        const float len=std::max(1e-6f,distances_[i+1]-distances_[i]);
        const float tx=(b.x-a.x)/len, tz=(b.z-a.z)/len;
        float rx=std::lerp(a.rx,b.rx,t), rz=std::lerp(a.rz,b.rz,t);
        const float normal=std::hypot(rx,rz);
        if (normal > 1e-5f) { rx/=normal; rz/=normal; }
        else { rx=-tz; rz=tx; }
        return {std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t),std::lerp(a.z,b.z,t),
                tx,tz,rx,rz,std::min(length(),distances_[i]+t*len),0,
                (b.y-a.y)/len,i};
    }
};
}
