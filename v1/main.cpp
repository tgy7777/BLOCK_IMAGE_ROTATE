#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <cstring>
using namespace std;

const int HEADER_SIZE = 54;
const int CHANNELS = 3;
const int BLOCK_ROWS = 12;
const int BLOCK_COLS = 12;

void rotate_block_inverse_(unsigned char* src, unsigned char* dst, int blockWidth, int blockHeight) {
    double angle = 150.0 * M_PI / 180.0;
    double cosA = cos(angle);
    double sinA = sin(angle);
    double cx = (blockWidth - 1) / 2.0;
    double cy = (blockHeight - 1) / 2.0;

    for (int y_new = 0; y_new < blockHeight; ++y_new) {
        for (int x_new = 0; x_new < blockWidth; ++x_new) {
            double dx = x_new - cx;
            double dy = y_new - cy;

            double x_old_f = cosA * dx - sinA * dy + cx;
            double y_old_f = sinA * dx + cosA * dy + cy;
            int x_old = floor(x_old_f);
            int y_old = floor(y_old_f);
            int newIndex = (y_new * blockWidth + x_new) * CHANNELS;

            if (x_old >= 0 && x_old < blockWidth && y_old >= 0 && y_old < blockHeight) {
                int oldIndex = (y_old * blockWidth + x_old) * CHANNELS;
                for (int c = 0; c < CHANNELS; ++c)
                    dst[newIndex + c] = src[oldIndex + c];
            } else {
                int clampX = max(0, min(blockWidth - 1, x_old));
                int clampY = max(0, min(blockHeight - 1, y_old));
                int oldIndex = (clampY * blockWidth + clampX) * CHANNELS;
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

    int rowSize = (width * CHANNELS + 3) & (~3);
    int paddedSize = rowSize * height;

    unsigned char* imageData = (unsigned char*)malloc(paddedSize);
    file.seekg(offset, ios::beg);
    for (int y = height - 1; y >= 0; --y)
        file.read(reinterpret_cast<char*>(&imageData[y * rowSize]), rowSize);
    file.close();

    int blockWidth = width / BLOCK_COLS;
    int blockHeight = height / BLOCK_ROWS;

    unsigned char* outputImage = (unsigned char*)malloc(paddedSize);
    memset(outputImage, 0, paddedSize);

    unsigned char* srcBlock = (unsigned char*)malloc(blockWidth * blockHeight * CHANNELS);
    unsigned char* dstBlock = (unsigned char*)malloc(blockWidth * blockHeight * CHANNELS);

    for (int by = 0; by < BLOCK_ROWS; ++by) {
        for (int bx = 0; bx < BLOCK_COLS; ++bx) {
            for (int y = 0; y < blockHeight; ++y) {
                for (int x = 0; x < blockWidth; ++x) {
                    int globalX = bx * blockWidth + x;
                    int globalY = by * blockHeight + y;
                    int srcIndex = (globalY * rowSize) + (globalX * CHANNELS);
                    int blockIndex = (y * blockWidth + x) * CHANNELS;
                    for (int c = 0; c < CHANNELS; ++c)
                        srcBlock[blockIndex + c] = imageData[srcIndex + c];
                }
            }

            rotate_block_inverse_(srcBlock, dstBlock, blockWidth, blockHeight);

            for (int y = 0; y < blockHeight; ++y) {
                for (int x = 0; x < blockWidth; ++x) {
                    int globalX = bx * blockWidth + x;
                    int globalY = by * blockHeight + y;
                    int dstIndex = (globalY * rowSize) + (globalX * CHANNELS);
                    int blockIndex = (y * blockWidth + x) * CHANNELS;
                    for (int c = 0; c < CHANNELS; ++c)
                        outputImage[dstIndex + c] = dstBlock[blockIndex + c];
                }
            }
        }
    }

    int fileSize = HEADER_SIZE + paddedSize;
    int dataOffset = HEADER_SIZE;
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

    cout << "Tüm bloklar 150 derece döndürüldü ve output/output.bmp olarak kaydedildi." << endl;
    return 0;
}