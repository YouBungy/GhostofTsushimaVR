#pragma once
#include "contact_geometry.h"

// A sphere under a general affine transform is an ellipsoid, not a capsule.
// Prepare its principal frame once; closest-point/sweep queries allocate nothing.
// Distance formulation: geometrictools.com/Documentation/DistancePointEllipseEllipsoid.pdf
namespace contact_ellipsoid {
using namespace contact_geometry;
struct Ellipsoid {
    V center{};V axis[3]{};double squaredRadius[3]{};bool valid=false;
    bool prepare(V c,const V transform[3]){
        *this=contact_ellipsoid::Ellipsoid();if(!finite(c)||!transform)return false;
        double matrix[3][3]{},q[3][3]={{1,0,0},{0,1,0},{0,0,1}};
        for(unsigned k=0;k<3;++k){if(!finite(transform[k]))return false;
            const double v[]={transform[k].x,transform[k].y,transform[k].z};
            for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)matrix[i][j]+=v[i]*v[j];}
        for(unsigned pass=0;pass<32;++pass){
            unsigned a=0,b=1;double largest=std::fabs(matrix[0][1]);
            for(unsigned i=0;i<3;++i)for(unsigned j=i+1;j<3;++j)if(std::fabs(matrix[i][j])>largest){largest=std::fabs(matrix[i][j]);a=i;b=j;}
            if(largest<1e-14*(matrix[0][0]+matrix[1][1]+matrix[2][2]))break;
            const double angle=.5*std::atan2(2*matrix[a][b],matrix[b][b]-matrix[a][a]);
            const double co=std::cos(angle),si=std::sin(angle),aa=matrix[a][a],bb=matrix[b][b],ab=matrix[a][b];
            for(unsigned k=0;k<3;++k)if(k!=a&&k!=b){const double u=matrix[k][a],v=matrix[k][b];
                matrix[k][a]=matrix[a][k]=co*u-si*v;matrix[k][b]=matrix[b][k]=si*u+co*v;}
            matrix[a][a]=co*co*aa-2*si*co*ab+si*si*bb;
            matrix[b][b]=si*si*aa+2*si*co*ab+co*co*bb;matrix[a][b]=matrix[b][a]=0;
            for(unsigned k=0;k<3;++k){const double u=q[k][a],v=q[k][b];q[k][a]=co*u-si*v;q[k][b]=si*u+co*v;}
        }
        for(unsigned i=0;i<3;++i){
            if(!std::isfinite(matrix[i][i])||matrix[i][i]<1e-10||matrix[i][i]>1e10)return false;
            squaredRadius[i]=matrix[i][i];axis[i]={float(q[0][i]),float(q[1][i]),float(q[2][i])};
        }
        center=c;valid=true;return true;
    }
    bool closest(V p,V &point,V &outNormal,double &signedDistance)const{
        if(!valid||!finite(p))return false;
        const V rel=sub(p,center);double y[3],x[3]{},measure=0,minR=squaredRadius[0],maxR=minR;
        for(unsigned i=0;i<3;++i){y[i]=preciseDot(rel,axis[i]);measure+=y[i]*y[i]/squaredRadius[i];minR=std::min(minR,squaredRadius[i]);maxR=std::max(maxR,squaredRadius[i]);}
        const bool inside=measure<1;
        // At a zero component on the shortest axis the multiplier may lie at
        // its pole. Handle that solution explicitly (including the center).
        bool pole=inside;unsigned shortest=0;double remaining=1;
        if(inside)for(unsigned i=0;i<3;++i){
            if(squaredRadius[i]-minR<=maxR*1e-13){shortest=i;if(std::fabs(y[i])>1e-14)pole=false;}
            else{x[i]=squaredRadius[i]*y[i]/(squaredRadius[i]-minR);remaining-=x[i]*x[i]/squaredRadius[i];}
        }
        pole=pole&&remaining>=0;
        if(pole)x[shortest]=std::sqrt(minR*remaining);
        else{
            double low=inside?-minR:0,high=inside?0:std::sqrt(maxR)*length(rel);
            // Monotone constraint sum(a_i^2 y_i^2 / (lambda+a_i^2)^2)=1.
            for(unsigned iteration=0;iteration<80;++iteration){
                const double mid=(low+high)*.5;if(mid==low||mid==high)break;double sum=0;
                for(unsigned i=0;i<3;++i){const double den=mid+squaredRadius[i];
                    if(den==0){if(y[i]!=0)sum=INFINITY;continue;}
                    sum+=squaredRadius[i]*y[i]*y[i]/(den*den);}
                if(sum>1)low=mid;else high=mid;
            }
            const double lambda=(low+high)*.5;
            for(unsigned i=0;i<3;++i){const double den=lambda+squaredRadius[i];
                if(den<=0)return false;x[i]=squaredRadius[i]*y[i]/den;}
        }
        V local{},gradient{};double distanceSquared=0;
        for(unsigned i=0;i<3;++i){local=add(local,mul(axis[i],float(x[i])));gradient=add(gradient,mul(axis[i],float(x[i]/squaredRadius[i])));distanceSquared+=(x[i]-y[i])*(x[i]-y[i]);}
        if(!normal(gradient,outNormal))return false;
        point=add(center,local);signedDistance=std::sqrt(distanceSquared)*(inside?-1:1);
        return finite(point)&&std::isfinite(signedDistance);
    }
    Status sweep(V from,V to,float radius,Touch &out)const{
        out={};if(!valid||!finite(from)||!finite(to)||!std::isfinite(radius)||radius<=0)return Status::Invalid;
        const V delta=sub(to,from);double time=0;
        for(unsigned iteration=0;iteration<80;++iteration){
            V point,n;double distance;
            if(!closest(add(from,mul(delta,float(time))),point,n,distance))return Status::Invalid;
            const double gap=distance-radius;
            if(gap<=2e-6){out={float(time),point,n};return Status::Hit;}
            // The tangent plane separates the whole convex volume. Advancing
            // to it is conservative; a center ray or inflated ellipsoid is not.
            const double closing=-preciseDot(delta,n);if(closing<=1e-12)return Status::Miss;
            const double next=time+gap/closing;if(next>1)return Status::Miss;
            if(next<=time)return Status::Invalid;time=next;
        }
        return Status::Invalid; // never report an unconverged sweep as clear
    }
};
}
