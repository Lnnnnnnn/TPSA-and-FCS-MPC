//
// Created by s1805689 on 24/05/2022.
//

#include "ap_header.h"


//void multimartix (float16_t a[N][P], float16_t b[P][M], float16_t out[N][M]){
//// function to multiple matrix
//    for (ap_int_4 i = 0; i < N; ++i) {
//        for (ap_int_ 4 j = 0; j < M; ++j) {
//            for (float16_t k = 0; k < P; ++k) {
//                out[i][j] += a[i][k] * b[k][j];
//            }
//        }
//    }
//};

void mulvector3x3(float16_h_t a[3][3], float16_t b[3], float16_t out[3]) {
    for (ap_int_4 i = 0; i < 3; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 k = 0; k < 3; ++k) {
#pragma HLS UNROLL
            out[i] += a[i][k] * b[k];
        }
    }
};


void mulvector3x3_1(float16_t b[3], float16_t out[3]) {
    float16_h_t a[3][3] = {
            {0.8165,  -0.0000, 0.5774},
            {-0.4082, 0.7071,  0.5774},
            {-0.4082, -0.7071, 0.5774}};
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=a
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=a

    for (ap_int_4 i = 0; i < 3; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 k = 0; k < 3; ++k) {
#pragma HLS UNROLL
            out[i] += a[i][k] * b[k];
        }
    }
}


void mulvector5x5(float16_h_t a[5][5], float16_t b[5], float16_t out[5]) {
    for (ap_int_4 i = 0; i < 5; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 k = 0; k < 5; ++k) {
#pragma HLS UNROLL
            out[i] += a[i][k] * b[k];
        }
    }
};

void mulvector5x6(float16_h_t a[5][6], float16_t b[6], float16_t out[5]) {
    for (ap_int_4 i = 0; i < 5; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 k = 0; k < 6; ++k) {
#pragma HLS UNROLL
            out[i] += a[i][k] * b[k];
        }
    }
};

void mulvector5x2(float16_h_t a[5][2], float16_t b[2], float16_t out[5]) {
    for (ap_int_4 i = 0; i < 5; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 k = 0; k < 2; ++k) {
#pragma HLS UNROLL
            out[i] += a[i][k] * b[k];
        }
    }
};


float_sp JcalcValue(float16_t xref[], float16_t xn_current[], ap_int_2 previous_state[], ap_int_2 current_state[],
                    APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
                    APFIX_16_QswConst_MOS Q_switchConst_MOS,
                    APFIX_16_Qcur Q_currentlim, float16_t CL) {

    APFIX_32_Qq Qq = 0;
    APFIX_32_Qsw Qsw = 0; // for J current doest matter
    APFIX_32_QswConst QswConst = 0;
    APFIX_32_Qcur Qcur = 0;

    APFIX_32_Qq Qgrid = Q_quad;
    APFIX_32_Qq Qcap = Q_quad_mos;

    float_sp temp;

//    float16_h_t T_alphabeta_to_abc_2[3][3] = {
//            {0.8165,  -0.0000, 0.5774},
//            {-0.4082, 0.7071,  0.5774},
//            {-0.4082, -0.7071, 0.5774}};
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=T_alphabeta_to_abc_2
//#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=T_alphabeta_to_abc_2
//
//    float16_t xnHF_abr[3] = {xn_current[1],xn_current[3],xn_current[4]};
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=xnHF_abr
//
//    float16_t xnHF_abc[3] = {0,0,0};
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=xnHF_abc
//
//    mulvector3x3(T_alphabeta_to_abc_2,xnHF_abr,xnHF_abc);

//    float16_t xn_abc_current[3] = {xnHF_abc[0],xnHF_abc[1],xnHF_abc[2]};
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=xn_abc_current

    APFIX_32_Qq temp_0 = xref[0] - xn_current[0];
    APFIX_32_Qq temp_1 = xref[1] - xn_current[1];
    APFIX_32_Qq temp_2 = xref[2] - xn_current[2];
    APFIX_32_Qq temp_3 = xref[3] - xn_current[3];
    APFIX_32_Qq temp_4 = xref[4] - xn_current[4];
    APFIX_32_Qq temp_5 = xref[5] - xn_current[5];

//    Qq = (temp_0 * temp_0 + temp_1 * temp_1 + temp_2 * temp_2 + temp_3 * temp_3 + temp_4 * temp_4 + temp_5 * temp_5);
//    Qq = (temp_0 * temp_0 + temp_1 * temp_1 * Q_quad + temp_2 * temp_2 * Q_quad_mos + temp_3 * temp_3 + temp_4 * temp_4 * Q_quad+ temp_5 * temp_5 * Q_quad_mos);
//    Qq = (temp_0 * temp_0 + temp_1 * temp_1 + temp_1 * temp_1  + temp_3 * temp_3 + temp_4 * temp_4 + temp_4 * temp_4);
    Qq = (temp_0 * temp_0 + temp_1 * temp_1 * Qgrid  + temp_2 * temp_2 * Qcap + temp_3 * temp_3 + temp_4 * temp_4 * Qgrid + temp_5 * temp_5 * Qcap);
//    Qq = (temp_0 * temp_0 + temp_1 * temp_1 + temp_3 * temp_3 + temp_4 * temp_4);


//    loop_region:
//    {
//#pragma HLS LOOP_MERGE

    for (ap_int_4 i = 0; i < 3; ++i) {
#pragma HLS PIPELINE off
//#pragma HLS UNROLL
        if (previous_state[i] != current_state[i]) {
            QswConst = QswConst + Q_switchConst_IGBT;
        }
    }

//    for (ap_int_4 i = 3; i < 6; ++i) {
//        if (previous_state[i] != current_state[i]) {
//            QswConst = QswConst + Q_switchConst_MOS;
//        }
//    }

//    for (ap_int_4 i = 0; i < 3; ++i) {
////#pragma HLS UNROLL
//        if (xn_abc_current[i] >= 0) {
//            Qcur += Q_currentlim * (xn_abc_current[i] > CL);
//        } else {
//            Qcur += Q_currentlim * ((-xn_abc_current[i]) > CL);
//        }
//    }

//    float16_t xn_abc_current_pos[3] = {0, 0, 0};
//
//    for (ap_int_4 i = 0; i < 3; ++i) {
//#pragma HLS UNROLL
//        xn_abc_current_pos[i] = xn_abc_current[i];
////        xn_abc_current_pos[i] = abs(xn_abc_current[i]);
//    }

//    for (ap_int_4 i = 0; i < 3; ++i) {
////#pragma HLS PIPELINE
////#pragma HLS UNROLL
//        if (xn_abc_current_pos[i] > CL) {
//            Qcur = Qcur + Q_currentlim;
//        }
//        if (xn_abc_current_pos[i] < -CL) {
//            Qcur = Qcur + Q_currentlim;
//        }
//    }

//    }

    float_sp Jcalc ;
    temp = Qq + QswConst;

//    cout << "Qq: " << Qq << ", QswConst: " << QswConst << ", Jcalc: " << Jcalc << endl;

//    float_sp Jcalc;

    if (Jcalc > 8000){
        Jcalc = 8000;
    } else{
        Jcalc = temp;
    }

    return Jcalc;
}

void statespace(float16_t xn_current[], float16_t u[], float16_t v[]) {

    float16_t Aterm[XNSIZE] = {0, 0, 0, 0, 0, 0};
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Aterm
    float16_t Bterm[XNSIZE] = {0, 0, 0, 0, 0, 0};
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Bterm
    float16_t Eterm[XNSIZE] = {0, 0, 0, 0, 0, 0};


#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Eterm
    float16_h_t Amatrix[XNSIZE][XNSIZE] = {{0.9384 ,   0.0615 ,  -0.0374, 0,      0,       0},
                                           {0.0615 ,   0.9384 ,   0.0374,  0,      0,       0},
                                           {0.8686 ,  -0.8686 ,   0.9648,  0,      0,       0},
                                           {0,      0,       0,       0.9384 ,   0.0615 ,  -0.0374},
                                           {0,      0,       0,       0.0615 ,   0.9384 ,   0.0374},
                                           {0,      0,       0,       0.8686 ,  -0.8686 ,   0.9648}};
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Amatrix


//Aterm
    Aterm[0] = xn_current[0] * Amatrix[0][0] + xn_current[1] * Amatrix[0][1] + xn_current[2] * Amatrix[0][2];
    Aterm[1] = xn_current[0] * Amatrix[1][0] + xn_current[1] * Amatrix[1][1] + xn_current[2] * Amatrix[1][2];
    Aterm[2] = xn_current[0] * Amatrix[2][0] + xn_current[1] * Amatrix[2][1] + xn_current[2] * Amatrix[2][2];
    Aterm[3] = xn_current[3] * Amatrix[3][3] + xn_current[4] * Amatrix[3][4] + xn_current[5] * Amatrix[3][5];
    Aterm[4] = xn_current[3] * Amatrix[4][3] + xn_current[4] * Amatrix[4][4] + xn_current[5] * Amatrix[4][5];
    Aterm[5] = xn_current[3] * Amatrix[5][3] + xn_current[4] * Amatrix[5][4] + xn_current[5] * Amatrix[5][5];


//Bterm
    Bterm[0] = u[0];
    Bterm[1] = u[1];
    Bterm[2] = u[2];
    Bterm[3] = u[3];
    Bterm[4] = u[4];
    Bterm[5] = u[5];

//Eterm
    Eterm[0] = v[0];
    Eterm[1] = v[1];
    Eterm[2] = v[2];
    Eterm[3] = v[3];
    Eterm[4] = v[4];
    Eterm[5] = v[5];

//    cout << "Bterm " << Bterm[0] << endl;
//    cout << "Bterm " << Bterm[1] << endl;
//    cout << "Bterm " << Bterm[2] << endl;
//    cout << "Bterm " << Bterm[3] << endl;
//    cout << "Bterm " << Bterm[4] << endl;
//    cout << " ------ "  << endl;


    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
        xn_current[i] = Aterm[i] + Bterm[i] + Eterm[i];
    }

}
