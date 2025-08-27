//
// Created by s1805689 on 24/05/2022.
//

#include "ap_header.h"
#include <fstream>
#include <sstream>

void MPCcore(ap_int_4 *y, float_sp Jin, float_sp *J, float16_t *Calc, ap_int_4 *allocationCal,
             float16_t xref[XNSIZE], float16_t x[XNSIZE], bool gateT[3], bool gate[6],
             float16_t v[VNSIZE], bool prestate[UNSIZE],
             APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
             APFIX_16_QswConst_MOS Q_switchConst_MOS,
             APFIX_16_Qcur Q_currentlim) {

#pragma HLS INTERFACE port=Calc register
#pragma HLS INTERFACE port=J register
#pragma HLS INTERFACE port=y register
#pragma HLS ARRAY_PARTITION  type=complete variable=v
#pragma HLS ARRAY_PARTITION  type=complete variable=x
#pragma HLS ARRAY_PARTITION  type=complete variable=xref
#pragma HLS ARRAY_PARTITION  type=complete variable=prestate

//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=x_pdic
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=gateT
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=gate

    float16_t xrefs[THREADNUM][XNSIZE];
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=xrefs
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=xrefs
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 j = 0; j < XNSIZE; ++j) {
#pragma HLS UNROLL
            xrefs[i][j] = xref[j];
        }
    }

//    float16_t xs[THREADNUM][XNSIZE];
//#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=xs
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=xs
//    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//#pragma HLS UNROLL
//        for (ap_int_4 j = 0; j < XNSIZE; ++j) {
//#pragma HLS UNROLL
//            xs[i][j] = x[j];
//        }
//    }

    float16_t vs[THREADNUM][VNSIZE];
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=vs
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=vs
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 j = 0; j < VNSIZE; ++j) {
#pragma HLS UNROLL
            vs[i][j] = v[j];
        }
    }

//    ap_int_2 prestates[THREADNUM][UNSIZE];
//#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=prestates
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=prestates
//    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//#pragma HLS UNROLL
//        for (ap_int_4 j = 0; j < UNSIZE; ++j) {
//#pragma HLS UNROLL
//            prestates[i][j] = prestate[j];
//        }
//    }


    float_sp Jmins[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Jmins
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        Jmins[i] = 8000000;
    }

//    cout << "Jmins " << Jmins[0] << " " << Jmins[3] << endl;

    float16_t CalcNums[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=CalcNums
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        CalcNums[i] = 0;
    }
    ap_int_4 nextgates[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=nextgates
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        nextgates[i] = 0;
    }

// MODIFY STATES BEGIN
ap_int_4 states[THREADNUM] ={0, 0, 0, 0, 0, 0, 0, 0};
// MODIFY STATES END
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=states

//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=states
//    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//#pragma HLS UNROLL
//        states[i] = 0;
//    }

    float16_t xn_currents[THREADNUM][XNSIZE];
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=xn_currents
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=xn_currents
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 j = 0; j < XNSIZE; ++j) {
#pragma HLS UNROLL
            xn_currents[i][j] = x[j];
        }
    }

    float16_t xn_visiteds[THREADNUM][HORIZON][XNSIZE];     //make xs to be the zero number
#pragma HLS ARRAY_PARTITION dim=3 type=complete variable=xn_visiteds
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=xn_visiteds
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=xn_visiteds
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 k = 0; k < XNSIZE; ++k) {
#pragma HLS UNROLL
            xn_visiteds[i][0][k] = x[k];
        }
    }

    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 j = 1; j < HORIZON; ++j) {
#pragma HLS UNROLL
            for (ap_int_4 k = 0; k < XNSIZE; ++k) {
#pragma HLS UNROLL
                xn_visiteds[i][j][k] = 0;
            }
        }
    }

    ap_int_4 indexs[THREADNUM]; // all index begin from worker
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=indexs
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        indexs[i] = 0;
    }

    ap_int_4 INIT_indexs[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=INIT_indexs
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        INIT_indexs[i] = 0;
    }



// MODIFY BRANCHS BEGIN
ap_int_4 branchs[THREADNUM] = {0, 1, 2, 3, 4, 5, 6, 7};
// MODIFY BRANCHS END
//    ap_int_4 branchs[THREADNUM] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 23, 24, 25, 26};
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=branchs


// MODIFY INIT_BRANCHS BEGIN
ap_int_4 INIT_branchs[THREADNUM] = {0, 1, 2, 3, 4, 5, 6, 7};
// MODIFY INIT_BRANCHS END
//    ap_int_4 INIT_branchs[THREADNUM] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 23, 24, 25, 26};
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=INIT_branchs


// MODIFY LOCATIONS BEGIN
ap_int_4 locations[THREADNUM][HORIZON] = {{0, 0},{1, 0},{2, 0},{3, 0},{4, 0},{5, 0},{6, 0},{7, 0}};;
// MODIFY LOCATIONS END
//ap_int_4 locations[THREADNUM][HORIZON] = {{0, 0, 0,0,0},{2, 0,0 ,0,0},{4, 0, 0,0,0},{6, 0,0, 0,0},{8, 0, 0,0},{10, 0,0,0, 0},{12, 0, 0,0,0},{14, 0, 0,0,0},{16, 0, 0,0,0},{18, 0,0,0, 0},{20, 0,0,0, 0},{22, 0,0, 0,0},{23, 0,0, 0,0},{24, 0,0, 0,0},{25, 0,0, 0,0},{26, 0,0,0, 0}};
//ap_int_4 locations[THREADNUM][HORIZON] = {{0, 0, 0,0},{2, 0,0 ,0},{4, 0, 0,0},{6, 0, 0,0},{8, 0, 0,0},{10, 0,0, 0},{12, 0, 0,0},{14, 0, 0,0},{16, 0, 0,0},{18, 0,0, 0},{20, 0,0, 0},{22, 0, 0,0},{23, 0, 0,0},{24, 0, 0,0},{25, 0, 0,0},{26, 0,0, 0}};
//ap_int_4 locations[THREADNUM][HORIZON] = {{0, 0, 0},{2, 0, 0},{4, 0, 0},{6, 0, 0},{8, 0, 0},{10, 0, 0},{12, 0, 0},{14, 0, 0},{16, 0, 0},{18, 0, 0},{20, 0, 0},{22, 0, 0},{23, 0, 0},{24, 0, 0},{25, 0, 0},{26, 0, 0}};
//    ap_int_4 locations[THREADNUM][HORIZON] = {{0,  0},
//                                              {2,  0},
//                                              {4,  0},
//                                              {6,  0},
//                                              {8,  0},
//                                              {10, 0},
//                                              {12, 0},
//                                              {14, 0},
//                                              {16, 0},
//                                              {18, 0},
//                                              {20, 0},
//                                              {22, 0},
//                                              {23, 0},
//                                              {24, 0},
//                                              {25, 0},
//                                              {26, 0}};

#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=locations
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=locations

// MODIFY LOCATIONS2 BEGIN
ap_int_4 locations2[THREADNUM][HORIZON] = {{0, 0},{1, 0},{2, 0},{3, 0},{4, 0},{5, 0},{6, 0},{7, 0}};;
// MODIFY LOCATIONS2 END
//ap_int_4 locations2[THREADNUM][HORIZON] = {{0, 0, 0,0,0},{2, 0,0 ,0,0},{4, 0, 0,0,0},{6, 0,0, 0,0},{8, 0, 0,0},{10, 0,0,0, 0},{12, 0, 0,0,0},{14, 0, 0,0,0},{16, 0, 0,0,0},{18, 0,0,0, 0},{20, 0,0,0, 0},{22, 0,0, 0,0},{23, 0,0, 0,0},{24, 0,0, 0,0},{25, 0,0, 0,0},{26, 0,0,0, 0}};
//ap_int_4 locations2[THREADNUM][HORIZON] = {{0, 0, 0,0},{2, 0,0 ,0},{4, 0, 0,0},{6, 0, 0,0},{8, 0, 0,0},{10, 0,0, 0},{12, 0, 0,0},{14, 0, 0,0},{16, 0, 0,0},{18, 0,0, 0},{20, 0,0, 0},{22, 0, 0,0},{23, 0, 0,0},{24, 0, 0,0},{25, 0, 0,0},{26, 0,0, 0}};
//ap_int_4 locations2[THREADNUM][HORIZON] = {{0, 0, 0},{2, 0, 0},{4, 0, 0},{6, 0, 0},{8, 0, 0},{10, 0, 0},{12, 0, 0},{14, 0, 0},{16, 0, 0},{18, 0, 0},{20, 0, 0},{22, 0, 0},{23, 0, 0},{24, 0, 0},{25, 0, 0},{26, 0, 0}};
//    ap_int_4 locations2[THREADNUM][HORIZON] = {{0,  0},
//                                               {2,  0},
//                                               {4,  0},
//                                               {6,  0},
//                                               {8,  0},
//                                               {10, 0},
//                                               {12, 0},
//                                               {14, 0},
//                                               {16, 0},
//                                               {18, 0},
//                                               {20, 0},
//                                               {22, 0},
//                                               {23, 0},
//                                               {24, 0},
//                                               {25, 0},
//                                               {26, 0}};
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=locations2
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=locations2


    float_sp J_currents[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=J_currents
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        J_currents[i] = 0;
    }


    float_sp J_visiteds[THREADNUM][HORIZON];
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=J_visiteds
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=J_visiteds
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 j = 0; j < HORIZON; ++j) {
#pragma HLS UNROLL
            J_visiteds[i][j] = 0;
        }
    }

    ap_int_4 helpedLists[THREADNUM][HORIZON];
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=helpedLists
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=helpedLists
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        for (ap_int_4 j = 0; j < HORIZON; ++j) {
#pragma HLS UNROLL
            helpedLists[i][j] = 0;
        }
    }


    float16_h_t E[6][2] = {{-0.0011, 0},
                           {-0.0386, 0},
                           {0.01760, 0},
                           {0,       -0.0011},
                           {0,       -0.0386},
                           {0,       0.01760}};
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=E
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=E


    float16_t v_temp[XNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=v_temp
    v_temp[0] = E[0][0] * v[0];
    v_temp[1] = E[1][0] * v[0];
    v_temp[2] = E[2][0] * v[0];
    v_temp[3] = E[3][1] * v[1];
    v_temp[4] = E[4][1] * v[1];
    v_temp[5] = E[5][1] * v[1];


    float16_t V_SETs[THREADNUM][XNSIZE];
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=V_SETs
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=V_SETs
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        V_SETs[i][0] = v_temp[0];
        V_SETs[i][1] = v_temp[1];
        V_SETs[i][2] = v_temp[2];
        V_SETs[i][3] = v_temp[3];
        V_SETs[i][4] = v_temp[4];
        V_SETs[i][5] = v_temp[5];
    }

//    queue<float16_t> HelperQueue;
    ap_int_4 HelperQueue[THREADNUM];

// MODIFY ASSIGNMENTLISTS BEGIN
ap_int_4 assignmentLists[THREADNUM] = {1, 2, 3, 4, 5, 6, 7, 8};
// MODIFY ASSIGNMENTLISTS END
//    ap_int_4 assignmentLists[THREADNUM] = {2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 23, 24, 25, 26, 27};

#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=assignmentLists

    bool GATE[8][3] = {{0, 0, 0},
                           {1, 0, 0},
                           {0, 1, 0},
                           {1, 1, 0},
                           {0, 0, 1},
                           {1, 0, 1},
                           {0, 1, 1},
                           {1, 1, 1}};

#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=GATE


    bool GATE_unzip[27][6] = {{0, 0, 0, 0, 0, 0},
                              {0, 0, 0, 0, 0, 1},
                              {0, 0, 0, 0, 1, 1},
                              {0, 0, 0, 1, 0, 0},
                              {0, 0, 0, 1, 0, 1},
                              {0, 0, 0, 1, 1, 1},
                              {0, 0, 1, 1, 0, 0},
                              {0, 0, 1, 1, 0, 1},
                              {0, 0, 1, 1, 1, 1},
                              {0, 1, 0, 0, 0, 0},
                              {0, 1, 0, 0, 0, 1},
                              {0, 1, 0, 0, 1, 1},
                              {0, 1, 0, 1, 0, 0},
                              {0, 1, 0, 1, 0, 1},
                              {0, 1, 0, 1, 1, 1},
                              {0, 1, 1, 1, 0, 0},
                              {0, 1, 1, 1, 0, 1},
                              {0, 1, 1, 1, 1, 1},
                              {1, 1, 0, 0, 0, 0},
                              {1, 1, 0, 0, 0, 1},
                              {1, 1, 0, 0, 1, 1},
                              {1, 1, 0, 1, 0, 0},
                              {1, 1, 0, 1, 0, 1},
                              {1, 1, 0, 1, 1, 1},
                              {1, 1, 1, 1, 0, 0},
                              {1, 1, 1, 1, 0, 1},
                              {1, 1, 1, 1, 1, 1}};

#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=GATE_unzip


    static float16_t U_SET[6][8] =
            {{0, 9.4478, -4.7239, 4.7239, -4.7239, 4.7239,  -9.4478, 0},
             {0, 0.2758, -0.1379, 0.1379, -0.1379, 0.1379,  -0.2758, 0},
             {0, 4.3149, -2.1575, 2.1575, -2.1575, 2.1575,  -4.3149, 0},
             {0, 0,      8.1821,  8.1821, -8.1821, -8.1821, 0,       0},
             {0, 0,      0.2388,  0.2388, -0.2388, -0.2388, 0,       0},
             {0, 0,      3.7368,  3.7368, -3.7368, -3.7368, 0,       0}};


#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=U_SET
#pragma HLS RESOURCE variable=U_SET[0] core=RAM_1P_BRAM
#pragma HLS RESOURCE variable=U_SET[1] core=RAM_1P_BRAM
#pragma HLS RESOURCE variable=U_SET[2] core=RAM_1P_BRAM
#pragma HLS RESOURCE variable=U_SET[3] core=RAM_1P_BRAM
#pragma HLS RESOURCE variable=U_SET[4] core=RAM_1P_BRAM
#pragma HLS RESOURCE variable=U_SET[5] core=RAM_1P_BRAM

    APFIX_16_Qquad Q_quads[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Q_quads
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        Q_quads[i] = Q_quad;
    }

    APFIX_16_Qquadmos Q_quad_moss[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Q_quad_moss
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        Q_quad_moss[i] = Q_quad_mos;
    }

    APFIX_16_QswConst_IGBT Q_switchConst_IGBTs[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Q_switchConst_IGBTs
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        Q_switchConst_IGBTs[i] = Q_switchConst_IGBT;
    }

    APFIX_16_QswConst_MOS Q_switchConst_MOSs[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Q_switchConst_MOSs
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        Q_switchConst_MOSs[i] = Q_switchConst_MOS;
    }

    APFIX_16_Qcur Q_currentlims[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=Q_currentlims
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        Q_currentlims[i] = Q_currentlim;
    }


    ap_int_4 helper_assignment_numbers[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=helper_assignment_numbers
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        helper_assignment_numbers[i] = 0;
    }


    float_sp minValue = 8000000;
//    cout << "minValue " << minValue << endl;

    ap_int_4 minIndex = 0;
    ap_int_4 backupNextGate = 0;

    // begin the while loop
    int round = 0;
    int allocationround = 0;
    float16_t CL = 22;
//    char name1[256];
//    sprintf(name1, "..\\data\\log2.txt");
//    fstream outFile(name1,ios::out);



//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    MPCcore_label0:
    for (int rd = 0; rd < 1; ++rd) {
#pragma HLS PIPELINE off

//            if (rd == 4) ;
//            cout << "\n -----round-----input" << rd <<endl;
//            for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//                cout << "worker " << i <<  " state " << states[i] <<  " index " << indexs[i] << " location " << locations2[i][0] << " " << locations2[i][1] << " " << " xn_current " << xn_currents[i][0] << " " << xn_currents[i][1] << " "<<  xn_currents[i][2] << " "<< xn_currents[i][3] << " "<< xn_currents[i][4] <<  " J "  << Jmins[i]<< endl;
//            }

        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
//                if (i == 15) ;
            SimplifyCal(&Jmins[i], &nextgates[i], locations2[i], prestate, xrefs[i], U_SET, GATE, x, V_SETs[i],
                        assignmentLists[i], Q_quads[i], Q_quad_moss[i], Q_switchConst_IGBTs[i], Q_switchConst_MOSs[i],
                        Q_currentlims[i], CL);
        }


        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
            if (Jmins[i] < minValue) {
                minValue = Jmins[i];
                backupNextGate = nextgates[i];
            }
        }

//    cout << "\n -----round-----output" << rd <<endl;
//    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//        cout << "worker " << i <<  " state " << states[i] <<  " index " << indexs[i] << " location " << locations2[i][0] << " " << locations2[i][1] << " " << " xn_current " << xn_currents[i][0] << " " << xn_currents[i][1] << " "<<  xn_currents[i][2] << " "<< xn_currents[i][3] << " "<< xn_currents[i][4] <<  " J "  << Jmins[i]<< endl;
//    }


    }

    minValue = minValue * 100;

    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        Jmins[i] = minValue;
    }
//

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////



    ap_int_4 k1 = 1;
    ap_int_4 k2 = 1;
    ap_int_4 k3 = 12;

    MPCcore_MainWhile:
//    while (MPCendCondition(states)) {
    while (true) {
//        if((locations[0][0] == locations[1][0]) && (locations[1][0] ==  locations[2][0]) && (locations[2][0] ==  locations[3][0])){



        ap_int_4 helper_number = 0;
        ap_int_4 worker_task_total_number = 0;

        ap_int_4 helper_task_div_number = 4;
//        if ((round == 10) or (round == 20) or (round >= 30)){
//        if (WorkerAllocationFrequency(states, indexs, locations, helper_task_div_number) && round > k1 && round % k3 == 0) {
        if (round >= k1 && round % k3 == 0) {
//        if (false) {
            allocationround += 1;
// MODIFY GETHELPERLIST BEGIN
ap_int_4 getHelperList[THREADNUM] = {-1, -1, -1, -1, -1, -1, -1, -1};
// MODIFY GETHELPERLIST END
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=getHelperList

// MODIFY GETWORKERLIST BEGIN
ap_int_4 getWokerList[THREADNUM] = {-1, -1, -1, -1, -1, -1, -1, -1};
// MODIFY GETWORKERLIST END
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=getWokerList

            MPCallocate_0627(states, xn_currents, xn_visiteds, indexs, INIT_indexs, branchs, INIT_branchs, locations,
                             J_currents, J_visiteds, helpedLists, HelperQueue, assignmentLists, getHelperList,
                             getWokerList, &helper_number, &worker_task_total_number);

            matchFunction_0627(states, xn_currents, xn_visiteds, indexs, INIT_indexs, branchs, INIT_branchs, locations,
                               J_currents, J_visiteds, helpedLists, HelperQueue, assignmentLists, getHelperList,
                               getWokerList, &helper_number, &worker_task_total_number, helper_assignment_numbers,
                               helper_task_div_number);

//        outFile << "\n -----MANAGEMENT ACTIVED-----input" << round <<endl;

        }

//        cout << "\n -----round-----input" << round <<endl;
//        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//            cout << "worker " << i <<  " state " << states[i] << " location " << locations[i][0] << " " << locations[i][1] << " " << locations[i][2] << " xn_current " << xn_currents[i][0] << " " << xn_currents[i][1] << " "<<  xn_currents[i][2] << " "<< xn_currents[i][3] << " "<< xn_currents[i][4] <<  " J "  << J_currents[i]<< endl;
//        }
//
//        outFile << "\n -----round-----input" << round <<endl;
//        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//            outFile << "worker " << i <<  " state " << states[i] << " location " << locations[i][0] << " " << locations[i][1] << " " << locations[i][2] << " xn_current " << xn_currents[i][0] << " " << xn_currents[i][1] << " "<<  xn_currents[i][2] << " "<< xn_currents[i][3] << " "<< xn_currents[i][4] <<  " J "  << J_currents[i]<< endl;
//        }

//        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//            cout << "worker " << i
//                 << " state " << states[i]
//                 << " location " << locations[i][0] << " " << locations[i][1] << "\n"
//                 << " xn_current " << xn_currents[i][0] << " " << xn_currents[i][1] << " " << xn_currents[i][2] << " "
//                 << xn_currents[i][3] << " " << xn_currents[i][4] << " " << xn_currents[i][5] << "\n"
//                 << " xn_visiteds1 " << xn_visiteds[i][0][0] << " " << xn_visiteds[i][0][1] << " "
//                 << xn_visiteds[i][0][2] << " " << xn_visiteds[i][0][3] << " " << xn_visiteds[i][0][4] << " " << xn_visiteds[i][0][5] << "\n"
//                 << " xn_visiteds2 " << xn_visiteds[i][1][0] << " " << xn_visiteds[i][1][1] << " "
//                 << xn_visiteds[i][1][2] << " " << xn_visiteds[i][1][3] << " " << xn_visiteds[i][1][4] << " " << xn_visiteds[i][1][5] << "\n"
//                 << " J_visiteds1 " << J_visiteds[i][0] << "\n"
//                 << " J_visiteds2 " << J_visiteds[i][1] << "\n"
//                 << " J " << J_currents[i] << endl;
//        }
//        cout << "-----round-----" << round << endl;
//        round += 1;

        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
//            if (i == 10){
//                cout << '123123' << endl;
//            }

            MPCthread(&Jmins[i], &CalcNums[i], &nextgates[i], &states[i], xn_currents[i], xn_visiteds[i],
                      &indexs[i], INIT_indexs[i], &branchs[i], INIT_branchs[i], locations[i], &J_currents[i],
                      J_visiteds[i],
                      helpedLists[i], assignmentLists[i], helper_assignment_numbers[i], xrefs[i], V_SETs[i], prestate,
                      Q_quads[i], Q_quad_moss[i], Q_switchConst_IGBTs[i], Q_switchConst_MOSs[i], Q_currentlims[i]);

        }


//        cout << "\n -----round----- output" << round <<endl;
//        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//            cout << "worker " << i <<  " state " << states[i] << " location " << locations[i][0] << " " << locations[i][1] << " " << locations[i][2] << " xn_current " << xn_currents[i][0] << " " << xn_currents[i][1] << " "<<  xn_currents[i][2] << " "<< xn_currents[i][3] << " "<< xn_currents[i][4] <<  " J "  << J_currents[i]<< endl;
//        }

//        outFile << "\n -----round-----out" << round <<endl;
//        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//            outFile << "worker " << i <<  " state " << states[i] << " location " << locations[i][0] << " " << locations[i][1] << " " << locations[i][2] << " xn_current " << xn_currents[i][0] << " " << xn_currents[i][1] << " "<<  xn_currents[i][2] << " "<< xn_currents[i][3] << " "<< xn_currents[i][4] <<  " J "  << J_currents[i]<< endl;
//        }
//

//        for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//            cout << "worker " << i
//                 << " state " << states[i]
//                 << " location " << locations[i][0] << " " << locations[i][1] << "\n"
//                 << " xn_current " << xn_currents[i][0] << " " << xn_currents[i][1] << " " << xn_currents[i][2] << " "
//                 << xn_currents[i][3] << " " << xn_currents[i][4] << " " << xn_currents[i][5] << "\n"
//                 << " xn_visiteds1 " << xn_visiteds[i][0][0] << " " << xn_visiteds[i][0][1] << " "
//                 << xn_visiteds[i][0][2] << " " << xn_visiteds[i][0][3] << " " << xn_visiteds[i][0][4] << " " << xn_visiteds[i][0][5] << "\n"
//                 << " xn_visiteds2 " << xn_visiteds[i][1][0] << " " << xn_visiteds[i][1][1] << " "
//                 << xn_visiteds[i][1][2] << " " << xn_visiteds[i][1][3] << " " << xn_visiteds[i][1][4] << " " << xn_visiteds[i][1][5] << "\n"
//                 << " J_visiteds1 " << J_visiteds[i][0] << "\n"
//                 << " J_visiteds2 " << J_visiteds[i][1] << "\n"
//                 << " J " << J_currents[i] << endl;
//        }

//        cout << "-----round-----" << round << endl;
//        round += 1;
//        float_sp k4 = 0.65;

        if (round > 20) {
            nextgates[minIndex] = backupNextGate;
            break;
        }

        if ((round % k2 == 0 && round != 0)) {
            ap_int_4 working_thread_count = 0;
            // find the minimum value
            for (ap_int_4 i = 0; i < THREADNUM; ++i) {
                if (Jmins[i] < minValue) {
                    minValue = Jmins[i];
                    minIndex = i;
                }
                if (states[i] != 2) {
                    working_thread_count += 1;
                }
            }
//        cout << "Jmin value " << minValue << endl;

            // set the minimum value for all Jmin
            for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
                Jmins[i] = minValue;
                nextgates[i] = nextgates[minIndex];
            }

            if (working_thread_count <= 0) {
                break;
            }

        }

        round += 1;


    }

    ap_int_4 ans = 0;

    if (round > 20) {
        ans = backupNextGate;
    } else {
        ans = nextgates[minIndex];
    }

//    ans = nextgates[minIndex];
//
//    ans = backupNextGate;



    // set the final output value
    *y = ans;
    *J = minValue;
// MODIFY CALCULATIONS BEGIN
    *Calc = round;
// MODIFY CALCULATIONS END
    *allocationCal = allocationround;


    gateT[0] = GATE[ans][0];
    gateT[1] = GATE[ans][1];
    gateT[2] = GATE[ans][2];

    gate[0] = GATE_unzip[ans][0];
    gate[1] = GATE_unzip[ans][1];
    gate[2] = GATE_unzip[ans][2];
    gate[3] = GATE_unzip[ans][3];
    gate[4] = GATE_unzip[ans][4];
    gate[5] = GATE_unzip[ans][5];


}

