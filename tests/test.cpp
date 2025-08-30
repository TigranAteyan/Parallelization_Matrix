#include <gtest/gtest.h>
#include "Matrix.hpp"

TEST(MatrixTest, DefaultConstructorCreatesEmptyMatrix)
{
    Matrix<int> m;
    EXPECT_TRUE(m.IsEmpty());
    EXPECT_EQ(m.RowCount(), 0);
    EXPECT_EQ(m.ColCount(), 0);
}

TEST(MatrixTest, ParamConstructorCreatesCorrectSize)
{
    Matrix<int> m(3, 4);
    EXPECT_EQ(m.RowCount(), 3);
    EXPECT_EQ(m.ColCount(), 4);
}

TEST(MatrixTest, SetAndGetWorkCorrectly)
{
    Matrix<int> m(2, 2);
    m.Set(0, 0, 42);
    m.Set(1, 1, 99);
    EXPECT_EQ(m.Get(0, 0), 42);
    EXPECT_EQ(m.Get(1, 1), 99);
}

TEST(MatrixTest, CopyConstructorCopiesCorrectly)
{
    Matrix<int> m1(2, 2);
    m1.Set(0, 0, 5);
    Matrix<int> m2 = m1;
    EXPECT_EQ(m2.Get(0, 0), 5);
}

TEST(MatrixTest, AssignmentOperatorCopiesCorrectly)
{
    Matrix<int> m1(2, 2);
    m1.Set(0, 1, 7);
    Matrix<int> m2;
    m2 = m1;
    EXPECT_EQ(m2.Get(0, 1), 7);
}

TEST(MatrixTest, AddMatrices)
{
    Matrix<int> a(2, 2);
    Matrix<int> b(2, 2);

    a.Set(0, 0, 1); a.Set(0, 1, 2);
    a.Set(1, 0, 3); a.Set(1, 1, 4);

    b.Set(0, 0, 10); b.Set(0, 1, 20);
    b.Set(1, 0, 30); b.Set(1, 1, 40);

    Matrix<int> c = a + b;

    EXPECT_EQ(c.Get(0, 0), 11);
    EXPECT_EQ(c.Get(0, 1), 22);
    EXPECT_EQ(c.Get(1, 0), 33);
    EXPECT_EQ(c.Get(1, 1), 44);
}

TEST(MatrixTest, SubMatrices)
{
    Matrix<int> a(2, 2);
    Matrix<int> b(2, 2);

    a.Set(0, 0, 15); a.Set(0, 1, 25);
    a.Set(1, 0, 35); a.Set(1, 1, 45);

    b.Set(0, 0, 5); b.Set(0, 1, 10);
    b.Set(1, 0, 20); b.Set(1, 1, 30);

    Matrix<int> c = a - b;

    EXPECT_EQ(c.Get(0, 0), 10);
    EXPECT_EQ(c.Get(0, 1), 15);
    EXPECT_EQ(c.Get(1, 0), 15);
    EXPECT_EQ(c.Get(1, 1), 15);
}

TEST(MatrixTest, MultiplyMatrixWithScalar)
{
    Matrix<int> a(2, 2);
    a.Set(0, 0, 1); a.Set(0, 1, 2);
    a.Set(1, 0, 3); a.Set(1, 1, 4);

    Matrix<int> b = a * 2;

    EXPECT_EQ(b.Get(0, 0), 2);
    EXPECT_EQ(b.Get(0, 1), 4);
    EXPECT_EQ(b.Get(1, 0), 6);
    EXPECT_EQ(b.Get(1, 1), 8);
}

TEST(MatrixTest, EqualityOperatorReturnsTrueForEqualMatrices)
{
    Matrix<int> a(2, 3);
    Matrix<int> b(2, 3);
    
    a.Fill(5);
    b.Fill(5);
    
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
}

TEST(MatrixTest, EqualityOperatorReturnsFalseForDifferentSizes)
{
    Matrix<int> a(2, 3);
    Matrix<int> b(3, 2);
    
    EXPECT_FALSE(a == b);
    EXPECT_TRUE(a != b);
}

TEST(MatrixTest, EqualityOperatorReturnsFalseForDifferentElements)
{
    Matrix<int> a(2, 2);
    Matrix<int> b(2, 2);
    
    a.Fill(1);
    b.Fill(1);
    b.Set(1, 1, 2);  
    
    EXPECT_FALSE(a == b);
    EXPECT_TRUE(a != b);
}

TEST(MatrixTest, ThrowsWhenOutOfRangeAccess)
{
    Matrix<int> m(2, 2);
    EXPECT_THROW(m.Get(2, 0), std::out_of_range);
    EXPECT_THROW(m.Get(0, 2), std::out_of_range);
    EXPECT_THROW(m.Set(3, 3, 10), std::out_of_range);
}

TEST(MatrixTest, FillSetsAllValues)
{
    Matrix<int> m(3, 3);
    m.Fill(7);
    for (int r = 0; r < m.RowCount(); r++)
        for (int c = 0; c < m.ColCount(); c++)
            EXPECT_EQ(m.Get(r, c), 7);
}

TEST(MatrixTest, MultiplyTwoMatrices)
{
    Matrix<int> a(2, 3);
    Matrix<int> b(3, 2);

    a.Set(0,0,1); a.Set(0,1,2); a.Set(0,2,3);
    a.Set(1,0,4); a.Set(1,1,5); a.Set(1,2,6);

    b.Set(0,0,7); b.Set(0,1,8);
    b.Set(1,0,9); b.Set(1,1,10);
    b.Set(2,0,11); b.Set(2,1,12);

    Matrix<int> c = a * b;

    EXPECT_EQ(c.Get(0,0), 58);
    EXPECT_EQ(c.Get(0,1), 64);
    EXPECT_EQ(c.Get(1,0), 139);
    EXPECT_EQ(c.Get(1,1), 154);
}

TEST(MatrixParallelTest, AddSmallMatricesCorrectly) {
    Matrix<int> a(2, 2);
    Matrix<int> b(2, 2);

    a.Set(0, 0, 1); a.Set(0, 1, 2);
    a.Set(1, 0, 3); a.Set(1, 1, 4);

    b.Set(0, 0, 10); b.Set(0, 1, 20);
    b.Set(1, 0, 30); b.Set(1, 1, 40);

    Matrix<int> c = a + b;

    EXPECT_EQ(c.Get(0, 0), 11);
    EXPECT_EQ(c.Get(0, 1), 22);
    EXPECT_EQ(c.Get(1, 0), 33);
    EXPECT_EQ(c.Get(1, 1), 44);
}

TEST(MatrixParallelTest, AddLargeMatricesParallelCorrectly) {
    const int N = 1000;
    Matrix<int> a(N, N), b(N, N);

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            a.Set(i, j, i + j);
            b.Set(i, j, j - i);
        }

    Matrix<int> c = a + b;

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            EXPECT_EQ(c.Get(i, j), 2*j);
}

TEST(MatrixParallelTest, MultiplySmallMatricesCorrectly) {
    Matrix<int> a(2, 3);
    Matrix<int> b(3, 2);

    a.Set(0,0,1); a.Set(0,1,2); a.Set(0,2,3);
    a.Set(1,0,4); a.Set(1,1,5); a.Set(1,2,6);

    b.Set(0,0,7); b.Set(0,1,8);
    b.Set(1,0,9); b.Set(1,1,10);
    b.Set(2,0,11); b.Set(2,1,12);

    Matrix<int> c = a * b;

    EXPECT_EQ(c.Get(0,0), 58);
    EXPECT_EQ(c.Get(0,1), 64);
    EXPECT_EQ(c.Get(1,0), 139);
    EXPECT_EQ(c.Get(1,1), 154);
}

TEST(MatrixParallelTest, MultiplyLargeMatricesParallelCorrectly) {
    const int N = 200;
    Matrix<int> a(N, N), b(N, N);

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            a.Set(i, j, 1);
            b.Set(i, j, 2);
        }

    Matrix<int> c = a * b;

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            EXPECT_EQ(c.Get(i, j), 2*N);
}

TEST(MatrixParallelTest, AddAndMultiplyConsistency) {
    Matrix<int> a(3, 3), b(3, 3);

    a.Fill(1);
    b.Fill(2);

    Matrix<int> sum = a + b;
    Matrix<int> prod = sum * a; 

    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            EXPECT_EQ(sum.Get(i,j), 3);
            EXPECT_EQ(prod.Get(i,j), 9);
        }
}
