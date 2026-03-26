#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mpi.h>

void GenerateRandomText(char* pData, int size) {
    srand((unsigned)time(NULL));
    for (int i = 0; i < size; i++) {
        pData[i] = (char)(32 + rand() % 95);
    }
}

void GenerateTestData(char* pData, int size) {
    const char* sample = "Hello, World! This is a test message for encryption.";
    int sampleLen = strlen(sample);
    for (int i = 0; i < size; i++) {
        pData[i] = sample[i % sampleLen];
    }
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
                const char* pKey, int keySize, int globalOffset) {
    for (int i = 0; i < size; i++) {
        pOutput[i] = pInput[i] ^ pKey[(globalOffset + i) % keySize];
    }
}

void XorDecrypt(const char* pInput, char* pOutput, int size,
                const char* pKey, int keySize, int globalOffset) {
    XorEncrypt(pInput, pOutput, size, pKey, keySize, globalOffset);
}

void SerialCaesarEncrypt(const char* pInput, char* pOutput, int size, int shift) {
    CaesarEncrypt(pInput, pOutput, size, shift);
}

void SerialXorEncrypt(const char* pInput, char* pOutput, int size,
                      const char* pKey, int keySize) {
    for (int i = 0; i < size; i++) {
        pOutput[i] = pInput[i] ^ pKey[i % keySize];
    }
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

int VerifyResult(const char* pA, const char* pB, int size) {
    for (int i = 0; i < size; i++) {
        if (pA[i] != pB[i]) return 0;
    }
    return 1;
}

void ProcessInitialization(char* &pData, char* &pEncrypted, char* &pDecrypted,
                           char* &pProcData, char* &pProcEncrypted, char* &pProcDecrypted,
                           int &size, int &localSize,
                           int* &pSendCounts, int* &pDispls,
                           int procRank, int procNum) {
    pSendCounts = new int[procNum];
    pDispls = new int[procNum];

    int restSize = size;
    pDispls[0] = 0;
    for (int i = 0; i < procNum; i++) {
        pSendCounts[i] = restSize / (procNum - i);
        restSize -= pSendCounts[i];
        if (i > 0) pDispls[i] = pDispls[i-1] + pSendCounts[i-1];
    }
    localSize = pSendCounts[procRank];

    pProcData = new char[localSize];
    pProcEncrypted = new char[localSize];
    pProcDecrypted = new char[localSize];

    if (procRank == 0) {
        pData = new char[size];
        pEncrypted = new char[size];
        pDecrypted = new char[size];
        GenerateRandomText(pData, size);
    }
}

void DataDistribution(char* pData, char* pProcData, int size, int localSize,
                      int* pSendCounts, int* pDispls, int procRank, int procNum) {
    MPI_Scatterv(pData, pSendCounts, pDispls, MPI_CHAR,
                 pProcData, localSize, MPI_CHAR, 0, MPI_COMM_WORLD);
}

void ResultReplication(char* pProcResult, char* pResult, int localSize,
                       int* pSendCounts, int* pDispls) {
    MPI_Gatherv(pProcResult, localSize, MPI_CHAR,
                pResult, pSendCounts, pDispls, MPI_CHAR, 0, MPI_COMM_WORLD);
}

void ProcessTermination(char* pData, char* pEncrypted, char* pDecrypted,
                        char* pProcData, char* pProcEncrypted, char* pProcDecrypted,
                        int* pSendCounts, int* pDispls, int procRank) {
    if (procRank == 0) {
        delete[] pData;
        delete[] pEncrypted;
        delete[] pDecrypted;
    }
    delete[] pProcData;
    delete[] pProcEncrypted;
    delete[] pProcDecrypted;
    delete[] pSendCounts;
    delete[] pDispls;
}

void TestResult(const char* pData, const char* pResult, int size,
                const char* label, int procRank, FILE* logFile) {
    if (procRank == 0) {
        const char* status = VerifyResult(pData, pResult, size) ? "PASSED" : "FAILED";
        printf("  %s verification: %s\n", label, status);
        fprintf(logFile, "  %s verification: %s\n", label, status);
    }
}

int main(int argc, char* argv[]) {
    int procNum, procRank;
    char* pData = NULL;          
    char* pEncrypted = NULL;     
    char* pDecrypted = NULL;     
    char* pProcData = NULL;      
    char* pProcEncrypted = NULL; 
    char* pProcDecrypted = NULL; 
    int* pSendCounts = NULL;     
    int* pDispls = NULL;         
    int size, localSize;

    int caesarShift = 3;
    const char* xorKey = "SecretKey123!@#";
    int keySize = strlen(xorKey);

    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &procNum);  
    MPI_Comm_rank(MPI_COMM_WORLD, &procRank); 

    FILE* logFile = NULL;
    if (procRank == 0) {
        logFile = fopen("parallel_results.txt", "w");
        printf("=== Parallel Cryptographic Algorithms Program ===\n");
        printf("Number of processes: %d\n\n", procNum);
        fprintf(logFile, "=== Parallel Cryptographic Algorithms Program ===\n");
        fprintf(logFile, "Number of processes: %d\n\n", procNum);
    }

    int testSizes[] = {1000, 10000, 100000, 500000, 1000000,
                       2000000, 5000000, 10000000};
    int numTests = 8;

    if (procRank == 0) {
        printf("%-15s | %-22s | %-14s | %-14s | %-22s | %-14s | %-14s\n",
               "Data Size",
               "Caesar Time (sec)", "Speedup", "Efficiency %",
               "XOR Time (sec)", "Speedup", "Efficiency %");
        printf("------------------------------------------------------------------------------------------------------------------\n");
        fprintf(logFile, "%-15s | %-22s | %-14s | %-14s | %-22s | %-14s | %-14s\n",
               "Data Size",
               "Caesar Time (sec)", "Speedup", "Efficiency %",
               "XOR Time (sec)", "Speedup", "Efficiency %");
        fprintf(logFile, "------------------------------------------------------------------------------------------------------------------\n");
    }

    for (int t = 0; t < numTests; t++) {
        size = testSizes[t];

        ProcessInitialization(pData, pEncrypted, pDecrypted,
                              pProcData, pProcEncrypted, pProcDecrypted,
                              size, localSize, pSendCounts, pDispls,
                              procRank, procNum);

        int globalOffset = pDispls[procRank];

        double serialCaesarTime = 0.0, serialXorTime = 0.0;
        if (procRank == 0) {
            char* pSerialBuf = new char[size];

            double sStart = MPI_Wtime();
            SerialCaesarEncrypt(pData, pSerialBuf, size, caesarShift);
            CaesarDecrypt(pSerialBuf, pSerialBuf, size, caesarShift);
            serialCaesarTime = MPI_Wtime() - sStart;

            sStart = MPI_Wtime();
            SerialXorEncrypt(pData, pSerialBuf, size, xorKey, keySize);
            SerialXorEncrypt(pSerialBuf, pSerialBuf, size, xorKey, keySize);
            serialXorTime = MPI_Wtime() - sStart;

            delete[] pSerialBuf;
        }

        MPI_Barrier(MPI_COMM_WORLD);   
        double startTime = MPI_Wtime(); 

        DataDistribution(pData, pProcData, size, localSize,
                         pSendCounts, pDispls, procRank, procNum);

        CaesarEncrypt(pProcData, pProcEncrypted, localSize, caesarShift);

        ResultReplication(pProcEncrypted, pEncrypted, localSize,
                          pSendCounts, pDispls);

        DataDistribution(pEncrypted, pProcEncrypted, size, localSize,
                         pSendCounts, pDispls, procRank, procNum);

        CaesarDecrypt(pProcEncrypted, pProcDecrypted, localSize, caesarShift);

        ResultReplication(pProcDecrypted, pDecrypted, localSize,
                          pSendCounts, pDispls);

        MPI_Barrier(MPI_COMM_WORLD);          
        double caesarTime = MPI_Wtime() - startTime; 

        if (procRank == 0 && size <= 1000) {
            TestResult(pData, pDecrypted, size, "Caesar", procRank, logFile);
        }

        MPI_Barrier(MPI_COMM_WORLD);
        startTime = MPI_Wtime();

        DataDistribution(pData, pProcData, size, localSize,
                         pSendCounts, pDispls, procRank, procNum);

        XorEncrypt(pProcData, pProcEncrypted, localSize,
                   xorKey, keySize, globalOffset);

        ResultReplication(pProcEncrypted, pEncrypted, localSize,
                          pSendCounts, pDispls);

        DataDistribution(pEncrypted, pProcEncrypted, size, localSize,
                         pSendCounts, pDispls, procRank, procNum);

        XorDecrypt(pProcEncrypted, pProcDecrypted, localSize,
                   xorKey, keySize, globalOffset);

        ResultReplication(pProcDecrypted, pDecrypted, localSize,
                          pSendCounts, pDispls);

        MPI_Barrier(MPI_COMM_WORLD);
        double xorTime = MPI_Wtime() - startTime;

        if (procRank == 0 && size <= 1000) {
            TestResult(pData, pDecrypted, size, "XOR", procRank, logFile);
        }

        if (procRank == 0) {
            double caesarSpeedup = (caesarTime > 0) ? serialCaesarTime / caesarTime : 0.0;
            double caesarEfficiency = (caesarSpeedup / procNum) * 100.0;
            double xorSpeedup = (xorTime > 0) ? serialXorTime / xorTime : 0.0;
            double xorEfficiency = (xorSpeedup / procNum) * 100.0;

            printf("%-15d | %-22.6f | %-14.2f | %-14.2f | %-22.6f | %-14.2f | %-14.2f\n",
                   size, caesarTime, caesarSpeedup, caesarEfficiency,
                   xorTime, xorSpeedup, xorEfficiency);
            fprintf(logFile, "%-15d | %-22.6f | %-14.2f | %-14.2f | %-22.6f | %-14.2f | %-14.2f\n",
                   size, caesarTime, caesarSpeedup, caesarEfficiency,
                   xorTime, xorSpeedup, xorEfficiency);
        }


        ProcessTermination(pData, pEncrypted, pDecrypted,
                           pProcData, pProcEncrypted, pProcDecrypted,
                           pSendCounts, pDispls, procRank);
    }

    if (procRank == 0) {
        printf("\nParallel program completed.\n");
        fprintf(logFile, "\nParallel program completed.\n");
        fclose(logFile);
    }

    MPI_Finalize();
    return 0;
}
