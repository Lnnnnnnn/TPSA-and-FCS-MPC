//
// Created by s1805689 on 25/04/2022.
//
#ifndef PHC_DFS_PARALLEL_AP_HEADER_H
#define PHC_DFS_PARALLEL_AP_HEADER_H

#include <ap_fixed.h>
#include <ap_int.h>
#include "hls_vector.h"
#include "vector"
#include <queue>
#include <iostream>

using namespace std;
//
typedef ap_fixed<16, 2> float16_h_t;
typedef ap_fixed<16, 10> float16_t;
typedef bool ap_int_2;
typedef ap_int<8> ap_int_4;
typedef ap_fixed<32, 24> float_sp;

typedef ap_fixed<32, 24> APFIX_32_Qq;
typedef ap_fixed<32, 24> APFIX_32_Qsw;
typedef ap_fixed<32, 24> APFIX_32_QswConst;
typedef ap_fixed<32, 24> APFIX_32_Qcur;

//typedef ap_fixed<4, 2> APFIX_16_Qquad;
//typedef ap_fixed<8, 2> APFIX_16_Qquadmos;
//typedef ap_fixed<10, 9> APFIX_16_QswConst_IGBT;
//typedef ap_fixed<8, 6> APFIX_16_QswConst_MOS;
//typedef ap_int<16> APFIX_16_Qcur;

typedef ap_fixed<16, 10> APFIX_16_Qquad;
typedef ap_fixed<16, 10> APFIX_16_Qquadmos;
typedef ap_fixed<16, 10> APFIX_16_QswConst_IGBT;
typedef ap_fixed<16, 10> APFIX_16_QswConst_MOS;
typedef ap_int<16> APFIX_16_Qcur;
//
//typedef float float16_h_t;
//typedef float float16_t;
//typedef bool ap_int_2;
//typedef int ap_int_4;
//typedef float float_sp;
//
//typedef float  APFIX_32_Qq;
//typedef float  APFIX_32_Qsw;
//typedef float  APFIX_32_QswConst;
//typedef float  APFIX_32_Qcur;
//
//typedef float APFIX_16_Qquad;
//typedef float APFIX_16_Qquadmos;
//typedef float APFIX_16_QswConst_IGBT;
//typedef float APFIX_16_QswConst_MOS;
//typedef float APFIX_16_Qcur;

const short XNSIZE = 6;
const short UNSIZE = 3;
const short VNSIZE = 2;

const short GATESIZE = 7;

// MODIFY HORIZON BEGIN
const short HORIZON = 2;
// MODIFY HORIZON END

// MODIFY THREADNUM BEGIN
const short THREADNUM = 8;
// MODIFY THREADNUM END

//Math Function
//void multimartix (float16_t a[N][P], float16_ t b[P][M], float16_t out[N][M]);
void mulvector3x3(float16_h_t a[3][3], float16_t b[3], float16_t out[3]);
void mulvector3x3(float16_h_t a[3][3], float16_t b[3], float16_t out[3]);
void mulvector3x3_1(float16_t b[3], float16_t out[3]);
void mulvector5x5(float16_t a[5][5], float16_t b[5], float16_t out[5]);

void mulvector5x6(float16_t a[5][6], float16_t b[6], float16_t out[5]);

void mulvector5x2(float16_t a[5][2], float16_t b[2], float16_t out[5]);

float_sp JcalcValue(float16_t xref[], float16_t xn_current[], ap_int_2 previous_state[], ap_int_2 current_state[],
                    APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
                    APFIX_16_QswConst_MOS Q_switchConst_MOS,
                    APFIX_16_Qcur Q_currentlim, float16_t CL);

void statespace(float16_t xn_current[], float16_t u[], float16_t v[]);


//Thread Function

void ThreadPE (float_sp *Jmin, float16_t *CalcNum, ap_int_4 *nextgate, ap_int_4 *state, float16_t xn_current[],
               float16_t xn_visited[][XNSIZE],
               ap_int_4 *index, const ap_int_4 &INIT_index, ap_int_4 *branch, const ap_int_4 &INIT_branch,
               ap_int_4 location[],
               float_sp *J_current, float_sp J_visited[],
               ap_int_4 helpedList[], const ap_int_4 &assignmentList, const ap_int_2 prestate[], ap_int_4 helper_assignment_number,
               float16_t xref[], float16_t U_SET[][8], ap_int_2 GATE[][UNSIZE],
               float16_t v[],
               APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
               APFIX_16_QswConst_MOS Q_switchConst_MOS,
               APFIX_16_Qcur Q_currentlim, float16_t CL);


void MPCworkstate(float_sp *Jmin, float16_t *CalcNum, ap_int_4 *nextgate, ap_int_4 *state, float16_t xn_current[],
                  float16_t xn_visited[][XNSIZE],
                  ap_int_4 *index, const ap_int_4 &INIT_index, ap_int_4 *branch, const ap_int_4 &INIT_branch,
                  ap_int_4 location[],
                  float_sp *J_current, float_sp J_visited[],
                  ap_int_4 helpedList[], const ap_int_4 &assignmentList, const ap_int_2 prestate[],
                  float16_t xref[], float16_t U_SET[][8], ap_int_2 GATE[][UNSIZE], float16_t v[],
                  APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
                  APFIX_16_QswConst_MOS Q_switchConst_MOS,
                  APFIX_16_Qcur Q_currentlim, float16_t CL);

void MPChelpstate(float_sp *Jmin, float16_t *CalcNum, ap_int_4 *nextgate, ap_int_4 *state, float16_t xn_current[],
                  float16_t xn_visited[][XNSIZE],
                  ap_int_4 *index, const ap_int_4 &INIT_index, ap_int_4 *branch, const ap_int_4 &INIT_branch,
                  ap_int_4 location[],
                  float_sp *J_current, float_sp J_visited[],
                  ap_int_4 helpedList[], const ap_int_4 &assignmentList, const ap_int_2 prestate[],
                  float16_t xref[], float16_t U_SET[][8], ap_int_2 GATE[][UNSIZE], float16_t v[],
                  APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
                  APFIX_16_QswConst_MOS Q_switchConst_MOS,
                  APFIX_16_Qcur Q_currentlim, float16_t CL);

void MPCthread(float_sp *Jmin, float16_t *CalcNum, ap_int_4 *nextgate, ap_int_4 *state, float16_t xn_current[],
               float16_t xn_visited[][XNSIZE],
               ap_int_4 *index, ap_int_4 INIT_index, ap_int_4 *branch, ap_int_4 INIT_branch, ap_int_4 location[],
               float_sp *J_current, float_sp J_visited[],
               ap_int_4 helpedList[], ap_int_4 assignmentList, ap_int_4 helper_assignment_number,
               float16_t xref[],  float16_t v[], const ap_int_2 prestate[],
               APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
               APFIX_16_QswConst_MOS Q_switchConst_MOS,
               APFIX_16_Qcur Q_currentlim);

bool MPCendCondition(ap_int_4 states[THREADNUM]);

bool WorkerAllocationFrequency(ap_int_4 states[THREADNUM], ap_int_4 indexs[THREADNUM], ap_int_4 locations[][HORIZON], ap_int_4 helper_task_div_number);


void MPCallocate_0627(ap_int_4 states[], float16_t xn_currents[][XNSIZE], float16_t xn_visiteds[][HORIZON][XNSIZE],
                      ap_int_4 indexs[], ap_int_4 INIT_indexs[], ap_int_4 branchs[], ap_int_4 INIT_branchs[],
                      ap_int_4 locations[][HORIZON],
                      float_sp J_currents[], float_sp J_visiteds[][HORIZON],
                      ap_int_4 helpedLists[][HORIZON], ap_int_4 HelperQueue[THREADNUM], ap_int_4 assignmentLists[],
                      ap_int_4 getHelperList[THREADNUM], ap_int_4 getWokerList[THREADNUM], ap_int_4 *helper_number,
                      ap_int_4 *worker_task_total_number);

void matchFunction_0627(ap_int_4 states[], float16_t xn_currents[][XNSIZE], float16_t xn_visiteds[][HORIZON][XNSIZE],
                        ap_int_4 indexs[], ap_int_4 INIT_indexs[], ap_int_4 branchs[], ap_int_4 INIT_branchs[],
                        ap_int_4 locations[][HORIZON],
                        float_sp J_currents[], float_sp J_visiteds[][HORIZON],
                        ap_int_4 helpedLists[][HORIZON], ap_int_4 HelperQueue[THREADNUM], ap_int_4 assignmentLists[],
                        ap_int_4 getHelperList[THREADNUM], ap_int_4 getWokerList[THREADNUM], ap_int_4 *helper_number,
                        ap_int_4 *worker_task_total_number, ap_int_4 helper_assignment_numbers[THREADNUM],
                        ap_int_4 helper_task_div_number);

//
//void MPCcollect(ap_int_4 states[], ap_int_4 HelperQueue[THREADNUM]);

void MPCcore(ap_int_4 *y, float_sp Jin, float_sp *J, float16_t *Calc, ap_int_4 *allocationCal,
             float16_t xref[XNSIZE], float16_t x[XNSIZE], bool gateT[3], bool gate[6],
             float16_t v[VNSIZE], bool prestate[UNSIZE],
             APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
             APFIX_16_QswConst_MOS Q_switchConst_MOS,
             APFIX_16_Qcur Q_currentlim);

void SimplifyCal(float_sp *Jmin, ap_int_4 *nextgate, ap_int_4 location[HORIZON],
                 const ap_int_2 prestate[UNSIZE],
                 float16_t xref[XNSIZE], float16_t U_SET[XNSIZE][8], ap_int_2 GATE[][UNSIZE], float16_t x[XNSIZE],
                 float16_t v[XNSIZE], const ap_int_4 &assignmentList,
                 APFIX_16_Qquad Qquad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT QswitchConst_IGBT,
                 APFIX_16_QswConst_MOS QswitchConst_MOS,
                 APFIX_16_Qcur Qcurrentlim, float16_t CL);
#endif //PHC_DFS_PARALLEL_AP_HEADER_H
