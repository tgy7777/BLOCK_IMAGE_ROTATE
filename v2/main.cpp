#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <cstring>
using namespace std;

constexpr int HEADER_SIZE = 54;
constexpr int CHANNELS = 3;
constexpr int BLOCK_ROWS = 12;
constexpr int BLOCK_COLS = 12;
constexpr double DEGREE = 150.0;
constexpr double PI = 3.141592653589793;

void rotate_block_150_optimized(const unsigned char* src, unsigned char* dst, const int blockWidth, const int blockHeight) {
    const double angle = DEGREE * PI / 180.0;
    const double cosA = cos(angle);
    const double sinA = sin(angle);
    const double cx = (blockWidth - 1) / 2.0;
    const double cy = (blockHeight - 1) / 2.0;

    for (int y_new = 0; y_new < blockHeight; ++y_new) {
        for (int x_new = 0; x_new < blockWidth; ++x_new) {
            const double dx = x_new - cx;
            const double dy = y_new - cy;
            const int x_old = static_cast<int>(floor(cosA * dx - sinA * dy + cx));
            const int y_old = static_cast<int>(floor(sinA * dx + cosA * dy + cy));
            const int newIndex = (y_new * blockWidth + x_new) * CHANNELS;

            if (x_old >= 0 && x_old < blockWidth && y_old >= 0 && y_old < blockHeight) {
                const int oldIndex = (y_old * blockWidth + x_old) * CHANNELS;
                for (int c = 0; c < CHANNELS; ++c)
                    dst[newIndex + c] = src[oldIndex + c];
            } else {
                const int clampX = max(0, min(blockWidth - 1, x_old));
                const int clampY = max(0, min(blockHeight - 1, y_old));
                const int oldIndex = (clampY * blockWidth + clampX) * CHANNELS;
                for (int c = 0; c < CHANNELS; ++c)
                    dst[newIndex + c] = src[oldIndex + c];
            }
        }
    }
}

int main() {
    const char* inputFile = "image/input.bmp";
    ifstream file(inputFile, ios::binary);
    if (!file) {
        cerr << "Girdi dosyası açılamadı!" << endl;
        return 1;
    }

    unsigned char header[HEADER_SIZE];
    file.read(reinterpret_cast<char*>(header), HEADER_SIZE);

    int width, height, offset;
    memcpy(&width,  &header[18], 4);
    memcpy(&height, &header[22], 4);
    memcpy(&offset, &header[10], 4);

    const int rowSize = (width * CHANNELS + 3) & (~3);
    const int paddedSize = rowSize * height;

    unsigned char* imageData = static_cast<unsigned char*>(malloc(paddedSize));
    file.seekg(offset, ios::beg);
    for (int y = height - 1; y >= 0; --y)
        file.read(reinterpret_cast<char*>(&imageData[y * rowSize]), rowSize);
    file.close();

    const int blockWidth = width / BLOCK_COLS;
    const int blockHeight = height / BLOCK_ROWS;

    unsigned char* outputImage = static_cast<unsigned char*>(malloc(paddedSize));
    memset(outputImage, 0, paddedSize);

    unsigned char* srcBlock = static_cast<unsigned char*>(malloc(blockWidth * blockHeight * CHANNELS));
    unsigned char* dstBlock = static_cast<unsigned char*>(malloc(blockWidth * blockHeight * CHANNELS));

    for (int by = 0; by < BLOCK_ROWS; ++by) {
        for (int bx = 0; bx < BLOCK_COLS; ++bx) {
            for (int y = 0; y < blockHeight; ++y) {
                for (int x = 0; x < blockWidth; ++x) {
                    const int globalX = bx * blockWidth + x;
                    const int globalY = by * blockHeight + y;
                    const int srcIndex = (globalY * rowSize) + (globalX * CHANNELS);
                    const int blockIndex = (y * blockWidth + x) * CHANNELS;
                    for (int c = 0; c < CHANNELS; ++c)
                        srcBlock[blockIndex + c] = imageData[srcIndex + c];
                }
            }

            rotate_block_150_optimized(srcBlock, dstBlock, blockWidth, blockHeight);

            for (int y = 0; y < blockHeight; ++y) {
                for (int x = 0; x < blockWidth; ++x) {
                    const int globalX = bx * blockWidth + x;
                    const int globalY = by * blockHeight + y;
                    const int dstIndex = (globalY * rowSize) + (globalX * CHANNELS);
                    const int blockIndex = (y * blockWidth + x) * CHANNELS;
                    for (int c = 0; c < CHANNELS; ++c)
                        outputImage[dstIndex + c] = dstBlock[blockIndex + c];
                }
            }
        }
    }

    const int fileSize = HEADER_SIZE + paddedSize;
    const int dataOffset = HEADER_SIZE;
    memcpy(&header[2], &fileSize, 4);
    memcpy(&header[10], &dataOffset, 4);

    const char* outputFile = "output/output.bmp";
    ofstream out(outputFile, ios::binary);
    out.write(reinterpret_cast<char*>(header), HEADER_SIZE);
    for (int y = height - 1; y >= 0; --y)
        out.write(reinterpret_cast<char*>(&outputImage[y * rowSize]), rowSize);
    out.close();

    free(imageData);
    free(outputImage);
    free(srcBlock);
    free(dstBlock);

    cout << "V2 tamamlandı: output/output.bmp olarak kaydedildi." << endl;
    return 0;
}
