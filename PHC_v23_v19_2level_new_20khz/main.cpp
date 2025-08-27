#include "ap_header.h"
#include <fstream>
#include <ctime>
#include <sstream>

void single_mpctest(){
//    time_t curr_time;
//    struct tm * curr_tm;
//
//    time(&curr_time);
//    curr_tm = localtime(&curr_time);
//
//    char name[256];
//    ofstream ofs;
//    ofstream result;
//
//    sprintf(name, "..\\Savedata\\data %d.%d %d-%d-%d.txt",curr_tm->tm_mon,curr_tm->tm_mday,curr_tm->tm_hour,curr_tm->tm_min,curr_tm->tm_sec);
//    ofs.open(name,ios::out);

//    float16_t xref[5] = {0.19087881,	0	,-8.629162969,	0	,0};
//    float16_t v[2] = {3.793179232,	-172.4937944};
//    float16_t x[5] = {0.735086543,	16.222326092	,-2.541413113,	-8.618533111	,5.034107035};
//    ap_int_2 prestate[6] = {0,	0,	1	,1	,0,	1};

    float16_t xref[6] = {97.91044998,	97.91044998,	168.4651499,	-1.500169546,	-1.500169546	,3.723417496};
    float16_t v[2] = {172.4787191,	-2.709512236};
    float16_t x[6] = {94.96810484,	104.4257352,	158.7103629,	-5.202417348,	-13.2724628	,41.74053088};
    ap_int_2 prestate[3] = {0,	1,	0};

    float16_t x_pdic[XNSIZE] = {0, 0};



    ap_int_4 y = 0.1;
    float_sp J = -1;
    float_sp Jin = 3000;
    float16_t Calc = -1;
    ap_int_4 allocationCal = -1;

    APFIX_16_Qquad Q_quad = 2;
    APFIX_16_Qquadmos Q_quad_mos = 0.1;
    APFIX_16_QswConst_IGBT Q_switchConst_IGBT = 1;
    APFIX_16_QswConst_MOS Q_switchConst_MOS = 10;
    APFIX_16_Qcur Q_currentlim = 8000;

    ap_int_2 gateT[3];
    bool gate_unzip[6];

    MPCcore(&y,Jin, &J,&Calc,&allocationCal, xref,x, gateT, gate_unzip,
            v,prestate,
            Q_quad, Q_quad_mos,
            Q_switchConst_IGBT,
            Q_switchConst_MOS, Q_currentlim);

    cout << y << endl;
    cout << J << endl;
    cout << Calc << endl;
    cout << allocationCal << endl;

    for (int i = 0; i < 3; ++i) {
        cout << gateT[i] << endl;
    }
//    ofs << y << endl;
//    ofs << J << endl;
//    ofs << Calc << endl;
//    ofs.close();

}

void all_mpcFileTest(){

    time_t curr_time;
    struct tm * curr_tm;
    time(&curr_time);
    curr_tm = localtime(&curr_time);

    char name[256];
//    sprintf(name, "..\\data\\Tv2 %d-%d %d-%d-%d.txt",curr_tm->tm_mon,curr_tm->tm_mday,curr_tm->tm_hour,curr_tm->tm_min,curr_tm->tm_sec);
    sprintf(name, "..\\data\\HARD-H%d-T%d.txt",HORIZON,THREADNUM);

    fstream outFile(name,ios::out);
    fstream inFile ("..\\new_n1_incback2.csv", ios::in);

    if (inFile.is_open()) {
        cout << "File has been opened" << endl;
    }
    else {
        cout << "NO FILE HAS BEEN OPENED" << endl;
    }


    vector<vector<string>> content;
    vector<string> row;
    string line, word;

    while (getline(inFile,line)){
        row.clear();
        stringstream str(line);

        while(getline(str, word, ',')){
            row.push_back(word);
        }

        content.push_back(row);

    }

    float xref_temp[XNSIZE] = {680.7330891, 0,680.7330891, 0,680.7330891, 0};
    float v_temp[VNSIZE] = {213.2217261, 656.2289962};
    float x_temp[XNSIZE] = {642.8562777, 248.1856559,642.8562777, 248.1856559,642.8562777, 248.1856559};
    float prestate_temp[UNSIZE] = {0, 1, 0};


    float16_t xref[XNSIZE] = {680.7330891, 0,680.7330891, 0,680.7330891, 0};
    float16_t v[VNSIZE] = {213.2217261, 656.2289962};
    float16_t x[XNSIZE] = {642.8562777, 248.1856559,642.8562777, 248.1856559,642.8562777, 248.1856559};
    ap_int_2 prestate[UNSIZE] = {0, 1, 0};
    float16_t x_pdc[XNSIZE] = {0, 0,0, 0,0, 0};
    int round = 0;
//    float16_t x_pdc[XNSIZE] = {0, 0, 0, 0,0};


    ap_int_4 y = -1;
    float_sp J = -1;
    float_sp Jin = 3000;
    float16_t Calc = -1;
    ap_int_4 allocationCal = -1;

    APFIX_16_Qquad Q_quad = 2;
    APFIX_16_Qquadmos Q_quad_mos = 0.1;
    APFIX_16_QswConst_IGBT Q_switchConst_IGBT = 10;
    APFIX_16_QswConst_MOS Q_switchConst_MOS = 10;
    APFIX_16_Qcur Q_currentlim = 8000;

    ap_int_2 gateT[3];
    bool gate_unzip[6];
    for (int i = 500; i < 20000; i++) {
        for (int j = 0; j < 6; ++j) {
            xref_temp[j] = stof(content[i][1 + j]);
            xref[j] = xref_temp[j];
        }
        for (int j = 0; j < 2; ++j) {
            v_temp[j] = stof(content[i][7 + j]);
            v[j] = v_temp[j];
        }
        for (int j = 0; j < 6; ++j) {
            x_temp[j] = stof(content[i][9 + j]);
            x[j] = x_temp[j];
        }
        for (int j = 0; j < 3; ++j) {
            prestate_temp[j] = stof(content[i][15 + j]);
            prestate[j] = prestate_temp[j];
        }


//        if (J < 20){
//            Jin = 20;
//        } else{
//            Jin = J * 1.5;
//        }

        MPCcore(&y,Jin,&J,&Calc,&allocationCal, xref,x, gateT, gate_unzip,
                v,prestate,
                Q_quad, Q_quad_mos,
                Q_switchConst_IGBT,
                Q_switchConst_MOS, Q_currentlim);



        cout << "---- current round is " << round << " ,total round is " << content.size() << " ---- " << endl;
        cout << y+1 << endl;
        cout << J << endl;
        cout << Calc << endl;
        cout << allocationCal << endl;
        round += 1;
        outFile << y+1 << " " << J << " " << Calc << " " << allocationCal << endl;


    }

    outFile.close();
    inFile.close();

    cout << "Finish Horizon: " << HORIZON << " Threadnum: " << THREADNUM << endl;
}


int main()
{

//    ap_int_2 GATE[27][3] =  {{-1, -1, -1},
//                             {-1, -1, 0},
//                             {-1, -1, 1},
//                             {-1, 0,  -1},
//                             {-1, 0,  0},
//                             {-1, 0,  1},
//                             {-1, 1,  -1},
//                             {-1, 1,  0},
//                             {-1, 1,  1},
//                             {0,  -1, -1},
//                             {0,  -1, 0},
//                             {0,  -1, 1},
//                             {0,  0,  -1},
//                             {0,  0,  0},
//                             {0,  0,  1},
//                             {0,  1,  -1},
//                             {0,  1,  0},
//                             {0,  1,  1},
//                             {1,  -1, -1},
//                             {1,  -1, 0},
//                             {1,  -1, 1},
//                             {1,  0,  -1},
//                             {1,  0,  0},
//                             {1,  0,  1},
//                             {1,  1,  -1},
//                             {1,  1,  0},
//                             {1,  1,  1}};


//    for (int i = 0; i < 27; ++i) {
//        for (int j = 0; j < 3; ++j) {
//            cout << GATE[i][j] ;
//        }
//        cout <<  endl;
//    }
//
//    single_mpctest();
    all_mpcFileTest();
//

    return 0;
}

