#include <iostream>
#include <string>
#include <locale>
#include <vector>
#include <fstream>
#include <thread>
#include <chrono>
#include <random>
#include <mutex>
#include <algorithm>
using namespace std;
enum { StartB = 1, StartM, Exit };

struct BankAccount {
    int id;
    string Name;
    int Balance;
    int BalanceNoSync;
    int BalanceSync;
};

mutex mtx;
mutex countMtx;
int withdrawMoney;
int countWithdrawMoney;
int interval;

void AboutProgram() {
    cout << "Соколов Артём" << endl;
    cout << "Программа по решению:" << endl;
    cout << "- задач с использованием потоков - анализ работы биллинговой системы с применением средств синхронизации и без них." << endl;
    cout << "- математических задач - анализ работы приложения по перемножению матриц с использованием потоков и без них." << endl;
}
int IntInput() {
    int value = 0;
    cin >> value;
    while (cin.fail())
    {
        cin.clear();
        cin.ignore(10000000000, '\n');
        cout << "Пожалуйста, введите число." << endl;
        cin >> value;
    }
    cin.ignore(10000000000, '\n');
    return value;
}

void InputFile(vector <BankAccount>& allInfo) {
    string Name;
    int Balance = 0;

    string path;

    ifstream fin;
    while (!fin.is_open()) {
        cout << " Введите путь к файлу для получения данных о клиентах банка: ";
        getline(cin, path);
        cin.ignore(10000000000, '\n');
        fin.open(path);
        if (!fin.is_open())
            perror("Ошибка открытия файла");
        else {
            int id = 0;
            while (!fin.eof()) {
                fin >> Name;
                fin >> Balance;

                if (Balance != 0) {
                    BankAccount newAcc{ id, Name, Balance, Balance, Balance };
                    allInfo.push_back(newAcc);
                }
                else if (Balance <= 0) {
                    cout << "Введены неверные данные (сумма на счету меньше нуля)." << endl;
                    int id = 0;
                    fin.close();
                    break;
                }

                Name = "";
                Balance = 0;
                id++;
            }
        }
    }
    fin.close();
}

bool Compare(const BankAccount a, const BankAccount b) {
    return a.id < b.id;
}

void ShowAcc(vector <BankAccount>& allInfo) {
    sort(allInfo.begin(), allInfo.end(), Compare);
    for (int i = 0; i < size(allInfo); i++) {
        cout << i + 1 << ". Фамилия: " << allInfo[i].Name << "; \tСчет: " << allInfo[i].Balance << endl;
    }
    cout << endl;
}

void ShowNoSyncAcc(vector <BankAccount>& allInfo) {
    sort(allInfo.begin(), allInfo.end(), Compare);
    for (int i = 0; i < size(allInfo); i++) {
        cout << i + 1 << ". Фамилия: " << allInfo[i].Name << "; \tСчет: " << allInfo[i].BalanceNoSync << endl;
    }
    cout << endl;
}

void ShowSyncAcc(vector <BankAccount>& allInfo) {
    sort(allInfo.begin(), allInfo.end(), Compare);
    for (int i = 0; i < size(allInfo); i++) {
        cout << i + 1 << ". Фамилия: " << allInfo[i].Name << "; \tСчет: " << allInfo[i].BalanceSync << endl;
    }
    cout << endl;
}

void OperationNoSync(int threadId, vector <BankAccount>& allInfo) {
    std::vector<int> accountIds;
    for (const auto& acc : allInfo) {
        accountIds.push_back(acc.id);
    }

    // Генератор случайных чисел для каждого потока
    thread_local std::mt19937 gen(std::random_device{}());
    std::shuffle(accountIds.begin(), accountIds.end(), gen);
    for (int accountId : accountIds) {

        double oldBalance = allInfo[accountId].BalanceNoSync;
        if (allInfo[accountId].BalanceSync >= withdrawMoney) {
            // Имитация обработки
            oldBalance -= withdrawMoney;
            std::this_thread::sleep_for(std::chrono::milliseconds(interval));
            allInfo[accountId].BalanceNoSync = oldBalance;
            // Блокировка для вывода
            {
                std::cout << "Поток " << threadId << " обработал счет " << accountId
                    << ". Списано: " << withdrawMoney << " | Было: " << oldBalance
                    << " | Остаток: " << allInfo[accountId].BalanceNoSync << std::endl;
            }
        }
        else {
            std::cout << "Поток " << threadId << ": недостаточно средств на счете "
                << accountId << " (" << allInfo[accountId].BalanceNoSync << ")" << std::endl;
        }
    }
}

void OperationWithSync(int threadId, vector <BankAccount>& allInfo) {
    std::vector<int> accountIds;
    for (const auto& acc : allInfo) {
        accountIds.push_back(acc.id);
    }

    // Генератор случайных чисел для каждого потока
    thread_local std::mt19937 gen(std::random_device{}());
    std::shuffle(accountIds.begin(), accountIds.end(), gen);

    for (int accountId : accountIds) {
        // Блокировка для операции со счетом
        std::lock_guard<std::mutex> bank_lock(mtx);

        if (allInfo[accountId].BalanceSync >= withdrawMoney) {
            // Имитация обработки
            std::this_thread::sleep_for(std::chrono::milliseconds(interval));

            double oldBalance = allInfo[accountId].BalanceSync;
            allInfo[accountId].BalanceSync -= withdrawMoney;

            // Блокировка для вывода
            {
                std::lock_guard<std::mutex> cout_lock(countMtx);
                std::cout << "Поток " << threadId << " обработал счет " << accountId
                    << ". Списано: " << withdrawMoney << " | Было: " << oldBalance
                    << " | Остаток: " << allInfo[accountId].BalanceSync << std::endl;
            }
        }
        else {
            std::lock_guard<std::mutex> cout_lock(countMtx);
            std::cout << "Поток " << threadId << ": недостаточно средств на счете "
                << accountId << " (" << allInfo[accountId].BalanceSync << ")" << std::endl;
            allInfo[accountId].BalanceSync = 0;
        }
    }
}

void AlgorithmBillingNoSync(vector <BankAccount>& allInfo) {
    auto start_time = chrono::high_resolution_clock::now();
    vector <thread> threads;
    int id = 0;
    for (int i = 0; i < countWithdrawMoney; ++i) {
        threads.emplace_back(OperationNoSync, i + 1, ref(allInfo));
    }
    for (auto& thread : threads) {
        thread.join();
    }
    auto end_time = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    cout << "Время работы алгоритма без синхронизации: " << duration.count() << " миллисекунд." << endl;
}

void AlgorithmBillingWithSync(vector <BankAccount>& allInfo) {
    auto start_time = std::chrono::high_resolution_clock::now();
    vector<std::thread> threads;
    for (int i = 0; i < countWithdrawMoney; ++i) {
        threads.emplace_back(OperationWithSync, i + 1, ref(allInfo));
    }

    for (auto& thread : threads) {
        thread.join();
    }
    auto end_time = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    cout << "Время работы алгоритма с синхронизацией: " << duration.count() << " миллисекунд." << endl;
}



void Billing(vector <BankAccount>& allInfo) {

    InputFile(allInfo);
    cout << "Загружены данные клиентов банка: " << endl;
    ShowAcc(allInfo);

    cout << "Сколько раз снять деньги? ";
    countWithdrawMoney = IntInput();

    cout << "Сколько денег снимать? ";
    withdrawMoney = IntInput();

    cout << "Какой интервал для операции установить?(мс) ";
    interval = IntInput();

    auto start_time = std::chrono::high_resolution_clock::now();
    AlgorithmBillingNoSync(allInfo);
    cout << endl << "Работа биллинговой системы без средств синхронизации." << endl;
    ShowNoSyncAcc(allInfo);
    AlgorithmBillingWithSync(allInfo);
    cout << endl << "Работа биллинговой системы с синхронизацией." << endl;
    ShowSyncAcc(allInfo);

    auto end_time = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    cout << "Время, которое потребовалось для завершения всех операций снятия: " << duration.count() << " миллисекунд." << endl;
    allInfo.clear();
}


//МАТЕМАТИЧЕСКАЯ ЗАДАЧА МАТРИЦЫ


// Класс для хранения матрицы и выполнения операций
class Matrix {
private:
    vector<vector<double>> data;
    size_t rows, cols;

public:
    Matrix(size_t rows, size_t cols) : rows(rows), cols(cols) {
        data.resize(rows, vector<double>(cols, 0));
    }

    void randomize(int choice) {
        for (size_t i = 0; i < rows; ++i) {
            for (size_t j = 0; j < cols; ++j) {
                if (choice == 1)
                    data[i][j] = rand() % 100000;
                else
                    data[i][j] = ((double)rand()) / ((double)rand());
            }
        }
    }

    // Установка значения элемента
    void set(size_t i, size_t j, double value) {
        data[i][j] = value;
    }

    // Получение значения элемента
    double get(size_t i, size_t j) const {
        return data[i][j];
    }

    // Получение количества строк
    size_t getRows() const {
        return rows;
    }

    // Получение количества столбцов
    size_t getCols() const {
        return cols;
    }

    // Вывод матрицы
    void print() const {
        for (size_t i = 0; i < rows; ++i) {
            for (size_t j = 0; j < cols; ++j) {
                cout << data[i][j] << "\t";
            }
            cout << endl;
        }
    }
};

// Функция для умножения части матриц (для одного потока)
void multiplyPart(const Matrix& a, const Matrix& b, Matrix& result, size_t startRow, size_t endRow, int value) {
    for (size_t i = startRow; i < endRow; ++i) {
        for (size_t j = 0; j < b.getCols(); ++j) {
            double sum = 0;
            for (size_t k = 0; k < a.getCols(); ++k) {
                sum += a.get(i, k) * b.get(k, j);
            }
            result.set(i, j, sum);
        }
        if (value == 2) {
            if (i == endRow * 0.5)
                cout << "Операция завершена наполовину. Подождите ещё чуть-чуть." << endl;
        }
    }
}

enum SAVEMENU {
    EditAll = 1,
    Back = 2
}; \
void Save(const Matrix mat) {
    bool WorkComplete = false;
    string path;
    ofstream fout;
    int choice = 0;
    do {
        path = "";
        cout << "Введите путь к файлу с которым хотите работать: ";
        cin >> path;
        fout.open(path);
        for (int i = 0; i < mat.getRows(); i++) {
            for (int j = 0; j < mat.getCols(); j++) {
                fout << mat.get(i, j) << " ";
            }
            fout << "\n";
            cout << "Данные успешно сохранены в файле." << endl;
            WorkComplete = true;
        }
        fout.close();
    } while (WorkComplete != true);
}

// Многопоточное умножение матриц
Matrix multiplyMatrices(const Matrix& a, const Matrix& b, size_t numThreads) {


    Matrix result(a.getRows(), b.getCols());

    vector<thread> threads;
    size_t rowsPerThread = a.getRows() / numThreads;
    size_t remainingRows = a.getRows() % numThreads;

    size_t startRow = 0;

    for (size_t i = 0; i < numThreads; ++i) {
        size_t endRow = startRow + rowsPerThread;
        if (i < remainingRows) {
            endRow++;
        }

        threads.emplace_back(multiplyPart, cref(a), cref(b), ref(result), startRow, endRow, 1);
        startRow = endRow;
    }

    for (auto& thread : threads) {
        thread.join();
    }

    return result;
}

int ChoiceOfInput() {
    int choice = 0;
    while (choice != 1 && choice != 2) {
        cout << "Выберите способ заполнения матрицы: \n";
        cout << "1 - целые числа \n";
        cout << "2 - действительные числа \n";
        cin >> choice;
        if (choice != 1 && choice != 2)
            cout << "Повторите ввод.\n";
    }
    return choice;
}


void StartMatrix() {
    srand(time(NULL));
    size_t rowsA = 0;
    size_t colsA = 0;
    size_t rowsB = 0;
    size_t colsB = 0;
    do {
        cout << endl << "Первая матрица. " << endl;
        cout << "Введите количество столбцов в первой матрице: ";
        colsA = IntInput();
        cout << "Введите количество строк в первой матрице: ";
        rowsA = IntInput();
        cout << endl << "Вторая матрица. " << endl;
        cout << "Введите количество столбцов в первой матрице: ";
        colsB = IntInput();
        cout << "Введите количество строк в первой матрице: ";
        rowsB = IntInput();
        if (colsA != rowsB) {
            cout << "Несовместимые размеры матриц для умножения." << endl;
            cout << "Введите размеры матриц заново" << endl;
        }

    } while (rowsA < 1 || colsA < 1 || colsB < 1 || rowsB < 1 || colsA != rowsB);
    //Ввод количества потоков
    size_t numThreads = 0;
    while (numThreads < 1) {
        cout << "Введите количество потоков: ";
        cin >> numThreads;
        if (numThreads < 1) {
            cout << "Неподходящее значение." << endl;
        }
    }

    // Создание и заполнение матриц
    Matrix a(rowsA, colsA);
    Matrix b(rowsB, colsB);
    int choice = ChoiceOfInput();
    a.randomize(choice);
    b.randomize(choice);

    cout << "Запускается многопоточное умножение." << endl;
    // Замер времени для многопоточного умножения
    auto start = chrono::high_resolution_clock::now();
    Matrix result = multiplyMatrices(a, b, numThreads);
    auto end = chrono::high_resolution_clock::now();

    chrono::duration<double> duration = end - start;
    cout << "Многопоточное умножение заняло: " << duration.count() << " секунд" << endl;
    cout << "Использовано потоков: " << numThreads << endl;


    // Для сравнения - однопоточное умножение
    cout << "Запускается однопоточное умножение" << endl;
    start = chrono::high_resolution_clock::now();
    multiplyPart(a, b, result, 0, a.getRows(), 2);
    end = chrono::high_resolution_clock::now();

    duration = end - start;
    cout << "Однопоточное умножение заняло: " << duration.count() << " секунд" << endl;

    string choiceSave = "";
    cout << "Хотите сохранить входные и выходные значения?\n";
    cout << "Чтобы сохранить введите 1.\n";
    cin >> choiceSave;
    if (choiceSave == "1") {
        cout << endl << "Сохранение первой матрицы:" << endl;
        Save(a);
        cout << "Сохранение второй матрицы:" << endl;
        Save(b);
        cout << "Сохранение результирующей матрицы:" << endl;
        Save(result);
    }
}




void Menu() {
    AboutProgram();
    int choice = 0;
    vector <BankAccount> allinfo;
    do {
        cout << endl << "Выберите пункт меню:" << endl;
        cout << "1. Выполнение работы биллинговой системы." << endl;
        cout << "2. Решение математической задачи по перемножению матриц." << endl;
        cout << "3. Выход из программы." << endl;

        choice = IntInput();
        switch (choice) {
        case StartB:
            Billing(allinfo);
            break;

        case StartM:
            StartMatrix();
            break;

        case Exit:
            break;
        }
    } while (choice != 3);
}

int main() {
    setlocale(LC_ALL, "Russian");
    Menu();
    return 0;
}