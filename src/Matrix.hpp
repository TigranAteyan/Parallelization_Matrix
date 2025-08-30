#ifndef MATRIX_H
#define MATRIX_H

#include "BufferMatrix.hpp"
#include <stdexcept>
#include <pthread.h>
#include <unistd.h>
#include <vector>
#include <algorithm>

template <typename T>
class Matrix : private BufferMatrix<T>
{
private:
    class RowProxy {
        T* data;
        int maxRow;
    public:
        RowProxy(T* rowData, int rowCount) : data(rowData), maxRow(rowCount) {}
        T& operator[](int row) {
            if (row < 0 || row >= maxRow)
                throw std::out_of_range("Invalid row index");
            return data[row];
        }
    };

    class ConstRowProxy {
        const T* data;
        int maxRow;
    public:
        ConstRowProxy(const T* rowData, int rowCount) : data(rowData), maxRow(rowCount) {}
        const T& operator[](int row) const {
            if (row < 0 || row >= maxRow)
                throw std::out_of_range("Invalid row index");
            return data[row];
        }
    };

    // ------------ Параллельные воркеры -------------
    static int cpu_count() {
#ifdef _GNU_SOURCE
        long n = sysconf(_SC_NPROCESSORS_ONLN);
        if (n > 0) return (int)n;
#endif
        return 4;
    }

    struct ThreadArgsAdd {
        const Matrix* A;
        const Matrix* B;
        Matrix* R;
        int colBegin;
        int colEnd;
    };

    struct ThreadArgsMul {
        const Matrix* A;
        const Matrix* B;
        Matrix* R;
        int colBegin;
        int colEnd;
    };

    static void* add_worker(void* p) {
        ThreadArgsAdd* a = static_cast<ThreadArgsAdd*>(p);
        const Matrix& A = *a->A;
        const Matrix& B = *a->B;
        Matrix& R = *a->R;
        for (int col = a->colBegin; col < a->colEnd; ++col) {
            for (int row = 0; row < A.rows; ++row) {
                R.buffer[col][row] = A.buffer[col][row] + B.buffer[col][row];
            }
        }
        return nullptr;
    }

    static void* mul_worker(void* p) {
        ThreadArgsMul* a = static_cast<ThreadArgsMul*>(p);
        const Matrix& A = *a->A;
        const Matrix& B = *a->B;
        Matrix& R = *a->R;
        for (int col = a->colBegin; col < a->colEnd; ++col) {
            for (int row = 0; row < A.rows; ++row)
                R.buffer[col][row] = T();
            for (int k = 0; k < A.cols; ++k) {
                const T bck = B.buffer[col][k];
                const T* Ak = A.buffer[k];
                T* Rcol = R.buffer[col];
                for (int row = 0; row < A.rows; ++row)
                    Rcol[row] += Ak[row] * bck;
            }
        }
        return nullptr;
    }

    static inline void split_columns(int cols, int parts, int idx, int& begin, int& end) {
        int base = cols / parts;
        int rem  = cols % parts;
        begin = idx * base + (idx < rem ? idx : rem);
        end   = begin + base + (idx < rem ? 1 : 0);
    }

public:
    Matrix() : BufferMatrix<T>() {}
    Matrix(int r, int c) : BufferMatrix<T>(r, c) {}
    Matrix(const Matrix& other) : BufferMatrix<T>(other) {}
    Matrix(Matrix&& other) noexcept : BufferMatrix<T>(std::move(other)) {}
    ~Matrix() = default;

    Matrix& operator=(const Matrix& other) {
        if (this != &other)
            BufferMatrix<T>::operator=(other);
        return *this;
    }
    Matrix& operator=(Matrix&& other) noexcept {
        if (this != &other)
            BufferMatrix<T>::operator=(std::move(other));
        return *this;
    }

    void Set(int row, int col, const T& value) {
        if (row < 0 || row >= this->rows || col < 0 || col >= this->cols)
            throw std::out_of_range("Index out of range");
        this->buffer[col][row] = value;
    }

    T Get(int row, int col) const {
        if (row < 0 || row >= this->rows || col < 0 || col >= this->cols)
            throw std::out_of_range("Index out of range");
        return this->buffer[col][row];
    }

    int RowCount() const { return this->rows; }
    int ColCount() const { return this->cols; }

    void Resize(int newRows, int newCols) {
        if (newRows < 0 || newCols < 0)
            throw std::out_of_range("Negative size");

        T** NewBuffer = new T*[newCols];
        int i = 0;
        try {
            for (; i < newCols; ++i) {
                NewBuffer[i] = new T[newRows];
                for (int j = 0; j < newRows; ++j) {
                    if (i < this->cols && j < this->rows)
                        NewBuffer[i][j] = this->buffer[i][j];
                    else
                        NewBuffer[i][j] = T();
                }
            }
        } catch (...) {
            for (int k = 0; k < i; ++k) delete[] NewBuffer[k];
            delete[] NewBuffer;
            throw;
        }
        this->Clear();
        this->buffer = NewBuffer;
        this->cols = newCols;
        this->rows = newRows;
    }

    void AddColumn(const T* colData) {
        T** NewBuffer = new T*[this->cols + 1];
        int i = 0;
        try {
            for (; i < this->cols; ++i) {
                NewBuffer[i] = new T[this->rows];
                for (int j = 0; j < this->rows; ++j)
                    NewBuffer[i][j] = this->buffer[i][j];
            }
            NewBuffer[this->cols] = new T[this->rows];
            for (int j = 0; j < this->rows; ++j)
                NewBuffer[this->cols][j] = colData[j];
        } catch (...) {
            for (int k = 0; k < i; ++k) delete[] NewBuffer[k];
            delete[] NewBuffer;
            throw;
        }
        this->Clear();
        this->buffer = NewBuffer;
        ++this->cols;
    }

    void RemoveColumn(int colIndex) {
        if (colIndex < 0 || colIndex >= this->cols)
            throw std::out_of_range("Index out of range");

        T** NewBuffer = new T*[this->cols - 1];
        int ni = 0;
        int i = 0;
        try {
            for (; i < this->cols; ++i) {
                if (i == colIndex) continue;
                NewBuffer[ni] = new T[this->rows];
                for (int j = 0; j < this->rows; ++j)
                    NewBuffer[ni][j] = this->buffer[i][j];
                ++ni;
            }
        } catch (...) {
            for (int k = 0; k < ni; ++k) delete[] NewBuffer[k];
            delete[] NewBuffer;
            throw;
        }
        this->Clear();
        this->buffer = NewBuffer;
        --this->cols;
    }

    // ---- Параллельное сложение ----
    Matrix operator+(const Matrix& other) const {
        if (this->rows != other.rows || this->cols != other.cols)
            throw std::invalid_argument("Matrix sizes must be equal");

        Matrix result(this->rows, this->cols);
        const int maxThreads = std::min(this->cols, cpu_count());
        if (maxThreads <= 1 || this->cols < 2) {
            for (int col = 0; col < this->cols; ++col)
                for (int row = 0; row < this->rows; ++row)
                    result.buffer[col][row] = this->buffer[col][row] + other.buffer[col][row];
            return result;
        }

        std::vector<pthread_t> threads(maxThreads);
        std::vector<ThreadArgsAdd> args(maxThreads);
        for (int i = 0; i < maxThreads; ++i) {
            int begin, end;
            split_columns(this->cols, maxThreads, i, begin, end);
            args[i] = ThreadArgsAdd{ this, &other, &result, begin, end };
            if (pthread_create(&threads[i], nullptr, &Matrix::add_worker, &args[i]) != 0)
                throw std::runtime_error("pthread_create failed in operator+");
        }
        for (int i = 0; i < maxThreads; ++i)
            pthread_join(threads[i], nullptr);

        return result;
    }

    // ---- Параллельное умножение ----
    Matrix operator*(const Matrix& other) const {
        if (this->cols != other.rows)
            throw std::invalid_argument("Matrix sizes not suitable for multiplication");

        Matrix result(this->rows, other.cols);
        const int maxThreads = std::min(other.cols, cpu_count());
        if (maxThreads <= 1 || other.cols < 2) {
            for (int col = 0; col < other.cols; ++col) {
                for (int row = 0; row < this->rows; ++row)
                    result.buffer[col][row] = T();
                for (int k = 0; k < this->cols; ++k) {
                    const T bck = other.buffer[col][k];
                    const T* Ak = this->buffer[k];
                    T* Rcol = result.buffer[col];
                    for (int row = 0; row < this->rows; ++row)
                        Rcol[row] += Ak[row] * bck;
                }
            }
            return result;
        }

        std::vector<pthread_t> threads(maxThreads);
        std::vector<ThreadArgsMul> args(maxThreads);
        for (int i = 0; i < maxThreads; ++i) {
            int begin, end;
            split_columns(other.cols, maxThreads, i, begin, end);
            args[i] = ThreadArgsMul{ this, &other, &result, begin, end };
            if (pthread_create(&threads[i], nullptr, &Matrix::mul_worker, &args[i]) != 0)
                throw std::runtime_error("pthread_create failed in operator*");
        }
        for (int i = 0; i < maxThreads; ++i)
            pthread_join(threads[i], nullptr);

        return result;
    }

    Matrix operator-(const Matrix& other) const {
        if (this->rows != other.rows || this->cols != other.cols)
            throw std::invalid_argument("Matrix sizes must be equal");

        Matrix result(this->rows, this->cols);
        for (int col = 0; col < this->cols; ++col)
            for (int row = 0; row < this->rows; ++row)
                result.buffer[col][row] = this->buffer[col][row] - other.buffer[col][row];
        return result;
    }

    Matrix operator*(const T& scalar) const {
        Matrix result(this->rows, this->cols);
        for (int col = 0; col < this->cols; ++col)
            for (int row = 0; row < this->rows; ++row)
                result.buffer[col][row] = this->buffer[col][row] * scalar;
        return result;
    }

    RowProxy operator[](int col) {
        if (col < 0 || col >= this->cols)
            throw std::out_of_range("Invalid column index");
        return RowProxy(this->buffer[col], this->rows);
    }

    ConstRowProxy operator[](int col) const {
        if (col < 0 || col >= this->cols)
            throw std::out_of_range("Invalid column index");
        return ConstRowProxy(this->buffer[col], this->rows);
    }

    bool operator==(const Matrix& other) const {
        if (this->rows != other.rows || this->cols != other.cols)
            return false;
        for (int col = 0; col < this->cols; ++col)
            for (int row = 0; row < this->rows; ++row)
                if (this->buffer[col][row] != other.buffer[col][row])
                    return false;
        return true;
    }

    bool operator!=(const Matrix& other) const {
        return !(*this == other);
    }

    bool IsEmpty() const { return this->cols == 0 || this->rows == 0 || this->buffer == nullptr; }
    bool IsSquare() const { return this->cols == this->rows; }

    void Fill(const T& value) {
        for (int col = 0; col < this->cols; ++col)
            for (int row = 0; row < this->rows; ++row)
                this->buffer[col][row] = value;
    }
};

#endif
