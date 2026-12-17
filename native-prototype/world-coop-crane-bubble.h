#pragma once

struct CoopCraneBubble {
    static constexpr double Separation=3.0;
    static constexpr double ContactMargin=.15;
    static constexpr double PositionEpsilon=3.0/65536.0;

    static constexpr double ShieldRadius=Separation/2, RevealRadius=2.5;
    static constexpr int MeshRim=176,MeshPole=255;
    // Intersect the visible dome sphere with a proximity sphere centered
    // on the other crane. The plane of their intersection is in dome-local Y.
    static double revealPlane(double distance){
        const double d=std::max(distance,Separation);
        if(d>=ShieldRadius+RevealRadius)return MeshPole;
        return MeshPole*(d*d+ShieldRadius*ShieldRadius-RevealRadius*RevealRadius)/(2*d*ShieldRadius);
    }

    struct Hit {double fraction=1;ContactVector normal;};
    static std::optional<Hit> sweep(ContactVector start,ContactVector end,ContactVector partner){
        const auto offset=start-partner;
        const auto delta=end-start;
        const double travel=delta.dot(delta);
        if(travel<=0)return {};
        const double radial=offset.dot(delta);
        const double relative=offset.dot(offset)-Separation*Separation;
        if(relative<=0){
            // A correction or level transition can start inside the margin.
            // Motion out of an overlap should remain available to both pilots.
            if(radial>=0)return {};
            const double length=offset.length();
            return Hit{0,length>PositionEpsilon?offset*(1/length):delta.unit()*-1};
        }
        if(radial>=0)return {};
        const double discriminant=radial*radial-travel*relative;
        if(discriminant<=0)return {};
        const double fraction=(-radial-std::sqrt(discriminant))/travel;
        if(fraction<0||fraction>=1)return {};
        return Hit{fraction,(offset+delta*fraction).unit()};
    }

    static ContactVector tangent(ContactVector vector,ContactVector normal){
        // Vertical terrain following is set independently. Project horizontal
        // motion so contact cannot change crane height or create a bounce.
        const double lengthSquared=normal.x*normal.x+normal.z*normal.z;
        if(lengthSquared<=0)return vector;
        const double inward=(vector.x*normal.x+vector.z*normal.z)/lengthSquared;
        if(inward<0){vector.x-=inward*normal.x;vector.z-=inward*normal.z;}
        return vector;
    }

    static bool near(ContactVector a,ContactVector b){
        return (a-b).length()<=Separation+ContactMargin;
    }
};
