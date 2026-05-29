#ifndef FLUIDSOLVER_H
#define FLUIDSOLVER_H

class FluidSolver {
public:
    static const int SIZE = 20;

    FluidSolver();
    ~FluidSolver();

    void step();
    void addDensity(int i, int j, int k, float amount);
    void addVelocity(int i, int j, int k, float fu, float fv, float fw);
    float getDensity(int i, int j, int k) const;

private:
    float *u, *v, *w, *u0, *v0, *w0;
    float *dens, *dens0;
    float dt, diff, visc;

    inline int IX(int i, int j, int k) const {
        return i + (SIZE+2)*j + (SIZE+2)*(SIZE+2)*k;
    }

    void add_source(float* x, float* s);
    void set_bnd(int b, float* x);
    void lin_solve(int b, float* x, float* x0, float a, float c);
    void diffuse_field(int b, float* x, float* x0, float d);
    void advect_field(int b, float* d, float* d0, float* fu, float* fv, float* fw);
    void project_field(float* fu, float* fv, float* fw, float* p, float* div);
    void dens_step();
    void vel_step();
};

#endif // FLUIDSOLVER_H
