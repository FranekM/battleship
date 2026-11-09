#ifndef MATRIX_H
#define MATRIX_H

#include <vector>
#include "render/Pixel.h"

using namespace std;

class Matrix {

    public:
        Matrix(int rows, int cols, Pixel val);
        Matrix(int rows, int cols);
        Matrix(Matrix &matrix);
        
        void set(int row, int col, Pixel val);
        Pixel get(int row, int col);

        int getRows();
        int getCols();

    private:
        int rows;
        int cols;
        vector<vector<Pixel>> matrix;


};

#endif // MATRIX_H