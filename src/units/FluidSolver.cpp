/*
 * 3D Fluid Solver — C++ port of solver3d.c
 * Based on: Jos Stam, "Real-Time Fluid Dynamics for Games", GDC 2003.
 * https://www.dgp.toronto.edu/public_user/stam/reality/Research/pdf/GDC03.pdf
 */

#include "FluidSolver.h"
#include <cstring>

#define SWAP(x0,x) { float* tmp=x0; x0=x; x=tmp; }
#define LINTIMES 10

FluidSolver::FluidSolver() : dt(0.1f), diff(0.0f), visc(0.0f) {
    int size = (SIZE+2)*(SIZE+2)*(SIZE+2);
    u    = new float[size](); v    = new float[size](); w    = new float[size]();
    u0   = new float[size](); v0   = new float[size](); w0   = new float[size]();
    dens = new float[size](); dens0= new float[size]();
}

FluidSolver::~FluidSolver() {
    delete[] u;  delete[] v;  delete[] w;
    delete[] u0; delete[] v0; delete[] w0;
    delete[] dens; delete[] dens0;
}

void FluidSolver::addDensity(int i, int j, int k, float amount) {
    dens0[IX(i,j,k)] += amount;
}

void FluidSolver::addVelocity(int i, int j, int k, float fu, float fv, float fw) {
    u0[IX(i,j,k)] += fu;
    v0[IX(i,j,k)] += fv;
    w0[IX(i,j,k)] += fw;
}

float FluidSolver::getDensity(int i, int j, int k) const {
    return dens[IX(i,j,k)];
}

void FluidSolver::step() {
    vel_step();
    dens_step();
    // Zero source arrays after every step — matches get_force_source() in 3dfluid.c which zeros
    // all prev arrays unconditionally each frame. vel_step/dens_step each do exactly 2 SWAPs per
    // variable, so member pointers return to original buffers and it is safe to clear here.
    int size = (SIZE+2)*(SIZE+2)*(SIZE+2);
    for (int i = 0; i < size; i++) u0[i] = v0[i] = w0[i] = dens0[i] = 0.0f;
}

void FluidSolver::add_source(float* x, float* s) {
    int size = (SIZE+2)*(SIZE+2)*(SIZE+2);
    for (int i = 0; i < size; i++) x[i] += dt * s[i];
}

void FluidSolver::set_bnd(int b, float* x) {
    int M = SIZE, N = SIZE, O = SIZE;

    for (int i = 1; i <= M; i++) {
        for (int j = 1; j <= N; j++) {
            x[IX(i,j,0)]   = b==3 ? -x[IX(i,j,1)] : x[IX(i,j,1)];
            x[IX(i,j,O+1)] = b==3 ? -x[IX(i,j,O)] : x[IX(i,j,O)];
        }
    }
    for (int i = 1; i <= N; i++) {
        for (int j = 1; j <= O; j++) {
            x[IX(0,i,j)]   = b==1 ? -x[IX(1,i,j)] : x[IX(1,i,j)];
            x[IX(M+1,i,j)] = b==1 ? -x[IX(M,i,j)] : x[IX(M,i,j)];
        }
    }
    for (int i = 1; i <= M; i++) {
        for (int j = 1; j <= O; j++) {
            x[IX(i,0,j)]   = b==2 ? -x[IX(i,1,j)] : x[IX(i,1,j)];
            x[IX(i,N+1,j)] = b==2 ? -x[IX(i,N,j)] : x[IX(i,N,j)];
        }
    }

    for (int i = 1; i <= M; i++) {
        x[IX(i,0,0)]     = 0.5f*(x[IX(i,1,0)]  +x[IX(i,0,1)]);
        x[IX(i,N+1,0)]   = 0.5f*(x[IX(i,N,0)]  +x[IX(i,N+1,1)]);
        x[IX(i,0,O+1)]   = 0.5f*(x[IX(i,0,O)]  +x[IX(i,1,O+1)]);
        x[IX(i,N+1,O+1)] = 0.5f*(x[IX(i,N,O+1)]+x[IX(i,N+1,O)]);
    }
    for (int i = 1; i <= N; i++) {
        x[IX(0,i,0)]     = 0.5f*(x[IX(1,i,0)]  +x[IX(0,i,1)]);
        x[IX(M+1,i,0)]   = 0.5f*(x[IX(M,i,0)]  +x[IX(M+1,i,1)]);
        x[IX(0,i,O+1)]   = 0.5f*(x[IX(0,i,O)]  +x[IX(1,i,O+1)]);
        x[IX(M+1,i,O+1)] = 0.5f*(x[IX(M,i,O+1)]+x[IX(M+1,i,O)]);
    }
    for (int i = 1; i <= O; i++) {
        x[IX(0,0,i)]     = 0.5f*(x[IX(0,1,i)]  +x[IX(1,0,i)]);
        x[IX(0,N+1,i)]   = 0.5f*(x[IX(0,N,i)]  +x[IX(1,N+1,i)]);
        x[IX(M+1,0,i)]   = 0.5f*(x[IX(M,0,i)]  +x[IX(M+1,1,i)]);
        x[IX(M+1,N+1,i)] = 0.5f*(x[IX(M+1,N,i)]+x[IX(M,N+1,i)]);
    }

    x[IX(0,0,0)]         = (x[IX(1,0,0)]    +x[IX(0,1,0)]    +x[IX(0,0,1)])    /3.0f;
    x[IX(0,N+1,0)]       = (x[IX(1,N+1,0)]  +x[IX(0,N,0)]    +x[IX(0,N+1,1)])  /3.0f;
    x[IX(M+1,0,0)]       = (x[IX(M,0,0)]    +x[IX(M+1,1,0)]  +x[IX(M+1,0,1)])  /3.0f;
    x[IX(M+1,N+1,0)]     = (x[IX(M,N+1,0)]  +x[IX(M+1,N,0)]  +x[IX(M+1,N+1,1)])/3.0f;
    x[IX(0,0,O+1)]       = (x[IX(1,0,O+1)]  +x[IX(0,1,O+1)]  +x[IX(0,0,O)])    /3.0f;
    x[IX(0,N+1,O+1)]     = (x[IX(1,N+1,O+1)]+x[IX(0,N,O+1)]  +x[IX(0,N+1,O)])  /3.0f;
    x[IX(M+1,0,O+1)]     = (x[IX(M,0,O+1)]  +x[IX(M+1,1,O+1)]+x[IX(M+1,0,O)]) /3.0f;
    x[IX(M+1,N+1,O+1)]   = (x[IX(M,N+1,O+1)]+x[IX(M+1,N,O+1)]+x[IX(M+1,N+1,O)])/3.0f;
}

void FluidSolver::lin_solve(int b, float* x, float* x0, float a, float c) {
    for (int l = 0; l < LINTIMES; l++) {
        for (int i = 1; i <= SIZE; i++)
        for (int j = 1; j <= SIZE; j++)
        for (int k = 1; k <= SIZE; k++) {
            x[IX(i,j,k)] = (x0[IX(i,j,k)] + a*(
                x[IX(i-1,j,k)] + x[IX(i+1,j,k)] +
                x[IX(i,j-1,k)] + x[IX(i,j+1,k)] +
                x[IX(i,j,k-1)] + x[IX(i,j,k+1)])) / c;
        }
        set_bnd(b, x);
    }
}

void FluidSolver::diffuse_field(int b, float* x, float* x0, float d) {
    float a = dt * d * SIZE * SIZE * SIZE;
    lin_solve(b, x, x0, a, 1.0f + 6.0f*a);
}

void FluidSolver::advect_field(int b, float* d, float* d0, float* fu, float* fv, float* fw) {
    float dtx = dt * SIZE;
    for (int i = 1; i <= SIZE; i++)
    for (int j = 1; j <= SIZE; j++)
    for (int k = 1; k <= SIZE; k++) {
        float x = i - dtx*fu[IX(i,j,k)];
        float y = j - dtx*fv[IX(i,j,k)];
        float z = k - dtx*fw[IX(i,j,k)];
        if (x < 0.5f) x = 0.5f; if (x > SIZE+0.5f) x = SIZE+0.5f;
        if (y < 0.5f) y = 0.5f; if (y > SIZE+0.5f) y = SIZE+0.5f;
        if (z < 0.5f) z = 0.5f; if (z > SIZE+0.5f) z = SIZE+0.5f;
        int i0=(int)x, i1=i0+1;
        int j0=(int)y, j1=j0+1;
        int k0=(int)z, k1=k0+1;
        float s1=x-i0, s0=1.0f-s1;
        float t1=y-j0, t0=1.0f-t1;
        float u1=z-k0, u0=1.0f-u1;
        d[IX(i,j,k)] =
            s0*(t0*u0*d0[IX(i0,j0,k0)] + t1*u0*d0[IX(i0,j1,k0)] +
                t0*u1*d0[IX(i0,j0,k1)] + t1*u1*d0[IX(i0,j1,k1)]) +
            s1*(t0*u0*d0[IX(i1,j0,k0)] + t1*u0*d0[IX(i1,j1,k0)] +
                t0*u1*d0[IX(i1,j0,k1)] + t1*u1*d0[IX(i1,j1,k1)]);
    }
    set_bnd(b, d);
}

void FluidSolver::project_field(float* fu, float* fv, float* fw, float* p, float* div) {
    for (int i = 1; i <= SIZE; i++)
    for (int j = 1; j <= SIZE; j++)
    for (int k = 1; k <= SIZE; k++) {
        div[IX(i,j,k)] = -1.0f/3.0f * (
            (fu[IX(i+1,j,k)] - fu[IX(i-1,j,k)]) / SIZE +
            (fv[IX(i,j+1,k)] - fv[IX(i,j-1,k)]) / SIZE +
            (fw[IX(i,j,k+1)] - fw[IX(i,j,k-1)]) / SIZE);
        p[IX(i,j,k)] = 0;
    }
    set_bnd(0, div); set_bnd(0, p);
    lin_solve(0, p, div, 1.0f, 6.0f);
    for (int i = 1; i <= SIZE; i++)
    for (int j = 1; j <= SIZE; j++)
    for (int k = 1; k <= SIZE; k++) {
        fu[IX(i,j,k)] -= 0.5f*SIZE*(p[IX(i+1,j,k)] - p[IX(i-1,j,k)]);
        fv[IX(i,j,k)] -= 0.5f*SIZE*(p[IX(i,j+1,k)] - p[IX(i,j-1,k)]);
        fw[IX(i,j,k)] -= 0.5f*SIZE*(p[IX(i,j,k+1)] - p[IX(i,j,k-1)]);
    }
    set_bnd(1, fu); set_bnd(2, fv); set_bnd(3, fw);
}

void FluidSolver::vel_step() {
    add_source(u, u0); add_source(v, v0); add_source(w, w0);
    SWAP(u0, u); diffuse_field(1, u, u0, visc);
    SWAP(v0, v); diffuse_field(2, v, v0, visc);
    SWAP(w0, w); diffuse_field(3, w, w0, visc);
    project_field(u, v, w, u0, v0);
    SWAP(u0, u); SWAP(v0, v); SWAP(w0, w);
    advect_field(1, u, u0, u0, v0, w0);
    advect_field(2, v, v0, u0, v0, w0);
    advect_field(3, w, w0, u0, v0, w0);
    project_field(u, v, w, u0, v0);
}

void FluidSolver::dens_step() {
    add_source(dens, dens0);
    SWAP(dens0, dens); diffuse_field(0, dens, dens0, diff);
    SWAP(dens0, dens); advect_field(0, dens, dens0, u, v, w);
    int size = (SIZE+2)*(SIZE+2)*(SIZE+2);
    for (int i = 0; i < size; i++) dens[i] *= 0.995f;
}
