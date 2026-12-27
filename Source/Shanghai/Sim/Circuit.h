#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace shsim {

struct TrackPoint {
    double x, y, yaw;
    double station = 0;
};

struct Projection {
    double s, offset;
};

// Plan view in metres. Surface.h adds height. Origin at timing control, +X ahead, +Y right.
// See Docs/Circuit.md for data provenance and the limits of this approximation.
class Circuit {
    struct V {
        double x, y;
        V operator+(V b) const { return {x + b.x, y + b.y}; }
        V operator-(V b) const { return {x - b.x, y - b.y}; }
        V operator*(double a) const { return {x * a, y * a}; }
        double dot(V b) const { return x * b.x + y * b.y; }
        double norm() const { return std::sqrt(dot(*this)); }
    };

    struct Curve {
        V a, b, c, d;
        Curve(V p, V q, V tangentP, V tangentQ)
            : a(p), b(tangentP), c((q - p) * 3 - tangentP * 2 - tangentQ),
              d((p - q) * 2 + tangentP + tangentQ) {}
        V pos(double t) const { return a + (b + (c + d * t) * t) * t; }
        V vel(double t) const { return b + (c * 2 + d * (3 * t)) * t; }
        V acc(double t) const { return c * 2 + d * (6 * t); }
    };

public:
    static constexpr double Length = 5451.0;
    // Landmark estimates for HUD and marker placement, never timing triggers.
    static constexpr double TurnS[16] = {
        550, 790, 902, 1010, 1346, 1580, 2023, 2354,
        2547, 2655, 3141, 3216, 3438, 4796, 4874, 5163
    };

    Circuit() {
        auto path = resample(densify(), 5451, 0.0);
        // Two circular 13 m filters soften digitisation noise at sharp hairpins.
        auto filtered = path;
        for (int pass = 0; pass < 2; ++pass) {
            for (std::size_t i = 0; i < path.size(); ++i) {
                V sum{};
                for (std::size_t j = 0; j < 13; ++j)
                    sum = sum + path[(i + j + path.size() - 6) % path.size()];
                filtered[i] = sum * (1.0 / 13);
            }
            path.swap(filtered);
        }

        const auto knots = resample(path, Count, 385.0);
        V axis = knots[1] - knots.back();
        axis = axis * (1 / axis.norm());
        const V right{-axis.y, axis.x};
        points.reserve(Count);
        for (const V knot : knots) {
            const V v = knot - knots.front();
            points.push_back({v.dot(axis), v.dot(right)});
        }

        curves.reserve(Count);
        // The knots are immutable. Split contiguous runs in two so every
        // wheel on every car can reuse a small read-only spatial index.
        bounds.reserve(256);
        buildBounds(0,Count);
        for (std::size_t i = 0; i < Count; ++i) {
            const V p = points[i], q = points[(i + 1) % Count];
            curves.emplace_back(p, q, (q - points[(i + Count - 1) % Count]) * 0.5,
                                (points[(i + 2) % Count] - p) * 0.5);
        }
    }

    TrackPoint at(double s) const {
        const double station = wrap(s);
        const double u = station / Step;
        const auto i = static_cast<std::size_t>(u);
        const Curve& curve = curves[i % Count];
        const V pos = curve.pos(u - i), vel = curve.vel(u - i);
        return {pos.x, pos.y, std::atan2(vel.y, vel.x),station};
    }

    // Closest centreline station in [0,Length). Positive offsets are driver's right.
    // Far from the track there can be two equally close sections.
    Projection project(double x, double y) const {
        const V query{x, y};
        std::size_t nearest = 0;
        double best = (points[0] - query).dot(points[0] - query);
        search(0,query,nearest,best);
        return refine(query,nearest,best);
    }

private:
    friend struct CircuitProjectionAudit;
    struct Bounds {
        V lo,hi;
        std::size_t first,end,right;
        double distance2(V p) const {
            const double dx=p.x-std::clamp(p.x,lo.x,hi.x);
            const double dy=p.y-std::clamp(p.y,lo.y,hi.y);
            return dx*dx+dy*dy;
        }
    };
    std::vector<Bounds> bounds;
    std::size_t buildBounds(std::size_t first,std::size_t end) {
        const auto node=bounds.size();
        Bounds box{points[first],points[first],first,end,0};
        for(auto i=first+1;i<end;++i) {
            box.lo.x=(std::min)(box.lo.x,points[i].x);
            box.lo.y=(std::min)(box.lo.y,points[i].y);
            box.hi.x=(std::max)(box.hi.x,points[i].x);
            box.hi.y=(std::max)(box.hi.y,points[i].y);
        }
        bounds.push_back(box);
        if(end-first>16) {
            const auto mid=(first+end)/2;
            buildBounds(first,mid);
            const auto right=buildBounds(mid,end);
            bounds[node].right=right;
        }
        return node;
    }
    void search(std::size_t node,V query,std::size_t& nearest,double& best) const {
        const Bounds& box=bounds[node];
        if(!box.right) {
            for(auto i=box.first;i<box.end;++i) {
                const V r=points[i]-query;
                const double d=r.dot(r);
                // Match the ascending linear scan even at a tied seam.
                if(d<best || (d==best && i<nearest)){nearest=i;best=d;}
            }
            return;
        }
        const auto left=node+1,right=box.right;
        const double a=bounds[left].distance2(query), b=bounds[right].distance2(query);
        // Visit the closer bounds first. Check the other side against the
        // updated distance, including ties and a guard for floating point.
        const auto visit=[&](std::size_t n,double d){
            if(d<=best+1.e-12*(1.+best))search(n,query,nearest,best);
        };
        if(a<=b){visit(left,a);visit(right,b);}
        else {visit(right,b);visit(left,a);}
    }
    Projection refine(V query,std::size_t nearest,double best) const {
        // Refine on both sides of the nearest sample. Minimise squared distance
        // on the same cubics used by at(), not the straight chords between knots.
        std::size_t index = nearest;
        double t = 0;
        for (std::size_t side = 0; side < 2; ++side) {
            const auto i = (nearest + Count - side) % Count;
            const Curve& c = curves[i];
            double u = static_cast<double>(side);
            for (int iter = 0; iter < 6; ++iter) {
                const V r = c.pos(u) - query, v = c.vel(u);
                const double h = v.dot(v) + r.dot(c.acc(u));
                if (h <= 1e-10) break;
                const double delta = r.dot(v) / h;
                u -= delta;
                if (u <= 0) { u = 0; break; }
                if (u >= 1) { u = 1; break; }
                if (std::abs(delta) < 1e-10) break;
            }
            const V r = c.pos(u) - query;
            const double dist = r.dot(r);
            if (dist < best) {
                index = i;
                t = u;
                best = dist;
            }
        }
        const V tangent = curves[index].vel(t);
        const V error = query - curves[index].pos(t);
        return {wrap((index + t) * Step),
                (tangent.x * error.y - tangent.y * error.x) / tangent.norm()};
    }

    static constexpr std::size_t Count = 1817;
    static constexpr double Step = Length / Count;
    std::vector<V> points;
    std::vector<Curve> curves;

    static double wrap(double s) {
        const double r = std::fmod(s, Length);
        const double positive = r < 0 ? r + Length : r;
        return positive >= Length ? 0.0 : positive;
    }

    // Closed, centripetal Catmull-Rom. The input alternates between very long
    // straights and knots a few metres apart at the apexes.
    static std::vector<V> densify() {
        static constexpr V geo[] = {
#include "ShanghaiCoordinates.inl"
        };
        constexpr std::size_t n = sizeof(geo) / sizeof(geo[0]);
        constexpr double degToM = 111195.0;
        const double eastScale = degToM * std::cos(31.34 * 3.141592653589793 / 180.0);
        V cp[n];
        for (std::size_t i = 0; i < n; ++i)
            cp[i] = {(geo[i].x - geo[0].x) * eastScale, (geo[0].y - geo[i].y) * degToM};
        auto slope = [&cp](std::size_t i) {
            const V a = cp[i] - cp[(i + n - 1) % n], b = cp[(i + 1) % n] - cp[i];
            const double l = std::sqrt(a.norm()), r = std::sqrt(b.norm());
            return (a * (r / l) + b * (l / r)) * (1 / (l + r));
        };

        std::vector<V> dense;
        dense.reserve(11000);
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t j = (i + 1) % n;
            const double length = (cp[j] - cp[i]).norm();
            const double dt = std::sqrt(length);
            const Curve c(cp[i], cp[j], slope(i) * dt, slope(j) * dt);
            const int pieces = static_cast<int>(std::ceil(length * 2));
            for (int k = 0; k < pieces; ++k)
                dense.push_back(c.pos(static_cast<double>(k) / pieces));
        }
        return dense;
    }

    // Arc-length resampling and uniform scale to the official lap distance.
    static std::vector<V> resample(const std::vector<V>& src, std::size_t count,
                                   double firstSourceStation) {
        std::vector<double> arc(src.size() + 1, 0.0);
        for (std::size_t i = 0; i < src.size(); ++i)
            arc[i + 1] = arc[i] + (src[(i + 1) % src.size()] - src[i]).norm();
        const double scale = Length / arc.back();
        std::vector<V> result;
        result.reserve(count);
        std::size_t j = 0;
        for (std::size_t i = 0; i < count; ++i) {
            const double target = wrap(Length * i / count - firstSourceStation) / scale;
            if (target < arc[j]) j = 0;
            while (j + 1 < src.size() && arc[j + 1] <= target) ++j;
            const double u = (target - arc[j]) / (arc[j + 1] - arc[j]);
            result.push_back((src[j] + (src[(j + 1) % src.size()] - src[j]) * u) * scale);
        }
        return result;
    }
};

} // namespace shsim
