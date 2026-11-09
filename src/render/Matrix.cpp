#include "render/Matrix.h"

Matrix::Matrix(int rows, int cols, Pixel val){
    this->rows = rows;
    this->cols = cols;
    for (int r = 0; r < rows; ++r) {
        this->matrix.emplace_back();
        for (int c = 0; c < cols; ++c) {
            this->matrix[r].push_back(Pixel(val));
        }
    }
}

Matrix::Matrix(int rows, int cols) {
    this->rows = rows;
    this->cols = cols;
    for (int r = 0; r < rows; ++r) {
        this->matrix.emplace_back();
        for (int c = 0; c < cols; ++c) {
            this->matrix[r].push_back(Pixel());
        }
    }
}

Matrix::Matrix(Matrix &matrix) {
    this->rows = matrix.getRows();
    this->cols = matrix.getCols();
    this->matrix = vector<vector<Pixel>>();
    for (int r = 0; r < rows; ++r) {
        this->matrix.emplace_back();
        for (int c = 0; c < cols; ++c) {
            this->matrix[r].push_back(matrix.get(r, c));
        }
    }
}

void Matrix::set(int row, int col, Pixel val) {
    matrix[row][col] = val;
}

Pixel Matrix::get(int row, int col) {
    return matrix[row][col];
}

int Matrix::getRows() {
    return rows;
}

int Matrix::getCols() {
    return cols;
}