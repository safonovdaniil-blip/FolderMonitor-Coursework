#pragma once

// fileCount - скільки файлів у тестовій папці, idleSec - тривалість вимірювання CPU,
// iterations - скільки файлів створювати для виміру затримки
void RunBenchmark(int fileCount, int idleSec, int iterations);
