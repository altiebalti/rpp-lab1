#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

void GenerateRandomText(char* pData, int size) {
    for (int i = 0; i < size; i++) {
        pData[i] = (char)(32 + rand() % 95);
    }
    pData[size] = '\0';
}

void GenerateTestData(char* pData, int size) {
    const char* sample = "Hello, World! This is a test message for encryption.";
    int sampleLen = strlen(sample);
    for (int i = 0; i < size; i++) {
        pData[i] = sample[i % sampleLen];
    }
    pData[size] = '\0';
}

void CaesarEncrypt(const char* pInput, char* pOutput, int size, int shift) {
    for (int i = 0; i < size; i++) {
        pOutput[i] = (char)((pInput[i] + shift) % 256);
    }
}

void CaesarDecrypt(const char* pInput, char* pOutput, int size, int shift) {
    for (int i = 0; i < size; i++) {
        pOutput[i] = (char)((pInput[i] - shift + 256) % 256);
    }
}

void XorEncrypt(const char* pInput, char* pOutput, int size,
                const char* pKey, int keySize) {
    for (int i = 0; i < size; i++) {
        pOutput[i] = pInput[i] ^ pKey[i % keySize];
    }
}

void XorDecrypt(const char* pInput, char* pOutput, int size,
                const char* pKey, int keySize) {
    XorEncrypt(pInput, pOutput, size, pKey, keySize);
}

void PrintData(const char* pData, int size, int maxPrint = 80) {
    int printSize = (size < maxPrint) ? size : maxPrint;
    for (int i = 0; i < printSize; i++) {
        if (pData[i] >= 32 && pData[i] < 127)
            printf("%c", pData[i]);
        else
            printf(".");
    }
    if (size > maxPrint) printf("...");
    printf("\n");
}

void PrintHex(const char* pData, int size, int maxPrint = 40) {
    int printSize = (size < maxPrint) ? size : maxPrint;
    for (int i = 0; i < printSize; i++) {
        printf("%02X ", (unsigned char)pData[i]);
    }
    if (size > maxPrint) printf("...");
    printf("\n");
}

int VerifyResult(const char* pOriginal, const char* pDecrypted, int size) {
    for (int i = 0; i < size; i++) {
        if (pOriginal[i] != pDecrypted[i]) return 0;
    }
    return 1;
}

int main() {
    FILE* logFile = fopen("serial_results.txt", "w");

    printf("=== Serial Cryptographic Algorithms Program ===\n\n");
    fprintf(logFile, "=== Serial Cryptographic Algorithms Program ===\n\n");

    int testSizes[] = {1000, 10000, 100000, 500000, 1000000,
                       2000000, 5000000, 10000000};
    int numTests = 8;

    int caesarShift = 3;
    const char* xorKey = "SecretKey123!@#";
    int keySize = strlen(xorKey);

    printf("--- Correctness Test (Size = 52) ---\n");
    fprintf(logFile, "--- Correctness Test (Size = 52) ---\n");
    {
        int size = 52;
        char* pData = new char[size + 1];
        char* pEncrypted = new char[size + 1];
        char* pDecrypted = new char[size + 1];

        GenerateTestData(pData, size);
        printf("Original:  "); PrintData(pData, size);

        CaesarEncrypt(pData, pEncrypted, size, caesarShift);
        printf("Caesar encrypted (hex): "); PrintHex(pEncrypted, size);
        CaesarDecrypt(pEncrypted, pDecrypted, size, caesarShift);
        printf("Caesar decrypted: "); PrintData(pDecrypted, size);
        const char* caesarResult = VerifyResult(pData, pDecrypted, size) ? "PASSED" : "FAILED";
        printf("Caesar verification: %s\n\n", caesarResult);
        fprintf(logFile, "Caesar verification: %s\n", caesarResult);

        XorEncrypt(pData, pEncrypted, size, xorKey, keySize);
        printf("XOR encrypted (hex):    "); PrintHex(pEncrypted, size);
        XorDecrypt(pEncrypted, pDecrypted, size, xorKey, keySize);
        printf("XOR decrypted:    "); PrintData(pDecrypted, size);
        const char* xorResult = VerifyResult(pData, pDecrypted, size) ? "PASSED" : "FAILED";
        printf("XOR verification: %s\n\n", xorResult);
        fprintf(logFile, "XOR verification: %s\n\n", xorResult);

        delete[] pData;
        delete[] pEncrypted;
        delete[] pDecrypted;
    }

    printf("--- Performance Experiments ---\n");
    fprintf(logFile, "--- Performance Experiments ---\n");
    printf("%-15s | %-20s | %-14s | %-14s | %-20s | %-14s | %-14s\n",
           "Data Size",
           "Caesar Time (sec)", "Speedup", "Efficiency %",
           "XOR Time (sec)", "Speedup", "Efficiency %");
    fprintf(logFile, "%-15s | %-20s | %-14s | %-14s | %-20s | %-14s | %-14s\n",
           "Data Size",
           "Caesar Time (sec)", "Speedup", "Efficiency %",
           "XOR Time (sec)", "Speedup", "Efficiency %");
    printf("--------------------------------------------------------------------------------------------------------------\n");
    fprintf(logFile, "--------------------------------------------------------------------------------------------------------------\n");

    srand((unsigned)time(NULL));

    for (int t = 0; t < numTests; t++) {
        int size = testSizes[t];
        char* pData = new char[size + 1];
        char* pEncrypted = new char[size + 1];
        char* pDecrypted = new char[size + 1];

        GenerateRandomText(pData, size);

        clock_t start = clock();
        CaesarEncrypt(pData, pEncrypted, size, caesarShift);
        CaesarDecrypt(pEncrypted, pDecrypted, size, caesarShift);
        clock_t finish = clock();
        double caesarTime = (double)(finish - start) / CLOCKS_PER_SEC;

        if (!VerifyResult(pData, pDecrypted, size)) {
            printf("ERROR: Caesar verification failed for size %d\n", size);
        }

        start = clock();
        XorEncrypt(pData, pEncrypted, size, xorKey, keySize);
        XorDecrypt(pEncrypted, pDecrypted, size, xorKey, keySize);
        finish = clock();
        double xorTime = (double)(finish - start) / CLOCKS_PER_SEC;

        if (!VerifyResult(pData, pDecrypted, size)) {
            printf("ERROR: XOR verification failed for size %d\n", size);
        }

        double caesarSpeedup = 1.0;
        double caesarEfficiency = 100.0;
        double xorSpeedup = 1.0;
        double xorEfficiency = 100.0;

        printf("%-15d | %-20.6f | %-14.2f | %-14.2f | %-20.6f | %-14.2f | %-14.2f\n",
               size, caesarTime, caesarSpeedup, caesarEfficiency,
               xorTime, xorSpeedup, xorEfficiency);
        fprintf(logFile, "%-15d | %-20.6f | %-14.2f | %-14.2f | %-20.6f | %-14.2f | %-14.2f\n",
               size, caesarTime, caesarSpeedup, caesarEfficiency,
               xorTime, xorSpeedup, xorEfficiency);

        delete[] pData;
        delete[] pEncrypted;
        delete[] pDecrypted;
    }

    printf("\nSerial program completed.\n");
    fprintf(logFile, "\nSerial program completed.\n");
    fclose(logFile);
    return 0;
}
