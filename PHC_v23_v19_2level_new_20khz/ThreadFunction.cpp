//
// Created by s1805689 on 24/05/2022.
//

#include "ap_header.h"

void ThreadPE (float_sp *Jmin, float16_t *CalcNum, ap_int_4 *nextgate, ap_int_4 *state, float16_t xn_current[],
              float16_t xn_visited[][XNSIZE],
              ap_int_4 *index, const ap_int_4 &INIT_index, ap_int_4 *branch, const ap_int_4 &INIT_branch,
              ap_int_4 location[],
              float_sp *J_current, float_sp J_visited[],
              ap_int_4 helpedList[], const ap_int_4 &assignmentList, ap_int_4 helper_assignment_number, const ap_int_2 prestate[],
              float16_t xref[], float16_t U_SET[][8], ap_int_2 GATE[][3],
              float16_t v[],
              APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
              APFIX_16_QswConst_MOS Q_switchConst_MOS,
              APFIX_16_Qcur Q_currentlim, float16_t CL){

    ap_int_4 indextemp = 0;
    ap_int_4 assignmentbegintemp = 0;
    ap_int_4 assignmenttemp = 0;
    if (*state == 0){
        indextemp = 0;
        assignmentbegintemp = 0;
        assignmenttemp = assignmentList;
    } else{
        indextemp = INIT_index;
        assignmentbegintemp = INIT_index;
        assignmenttemp = INIT_branch + helper_assignment_number;
    }

// STEP 1: Pruning
// If J_current is larger than Jmin, No reason to go to deeper level or move in same level.
    if (*J_current >= *Jmin) {
//        cout << "in to STEP1" << endl;

        while (*J_current >= *Jmin && *index > indextemp) {
#pragma HLS PIPELINE off
            location[*index] = 0;
            *J_current = *J_current - J_visited[*index];
            *index = *index - 1;
            *branch = location[*index];
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
        }

        // if this level have helper larger than gatesize
        TFLOOP3:
        while (*branch + helpedList[*index] >= GATESIZE && *index > indextemp) {

            location[*index] = 0;
            helpedList[*index] = 0;

            *J_current = *J_current - J_visited[*index];
            *index = *index - 1;
            *branch = location[*index];

            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
        }


// move to new position
        *branch = *branch + helpedList[*index] + 1;
        helpedList[*index] = 0;
        location[*index] = *branch;

// check finish assginment
        if (location[assignmentbegintemp] == assignmenttemp) {
            *state = 2;
            *index = -1;
            *branch = -1;

            for (ap_int_4 i = 0; i < HORIZON; i++) // set location to be zero
            {
#pragma HLS UNROLL
                location[i] = -1;
            }

            *J_current = -1;

            for (ap_int_4 i = 0; i < HORIZON; i++) // set helpedList to be zero
            {
#pragma HLS UNROLL
                helpedList[i] = 0;
            }
        }
        return;
    }

// STEP 2: Calculate state-space function and cost value for new J_current
    *CalcNum = *CalcNum + 1;  // count the total calcNum

    float16_t u[XNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=u
    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
        u[i] = U_SET[i][location[*index]];
    }

    ap_int_2 previous_state[UNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=previous_state
    if (*index == 0) {
        for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
            previous_state[i] = prestate[i];
        }
    } else {
        for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
            previous_state[i] = GATE[location[*index - 1]][i];
        }
    }

    ap_int_2 current_state[UNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=current_state
    for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
        current_state[i] = GATE[location[*index]][i];
    }

    statespace(xn_current, u, v);


    float_sp Jcalc = JcalcValue(xref, xn_current, previous_state, current_state,
                                Q_quad, Q_quad_mos, Q_switchConst_IGBT, Q_switchConst_MOS, Q_currentlim, CL);

    *J_current = *J_current + Jcalc;


// STEP 3: Determine the next location
    if (*index == HORIZON - 1) {
        if (*J_current < *Jmin) {
            *Jmin = *J_current;
            *nextgate = location[0];
        }
        if (*branch + helpedList[*index] < GATESIZE) {
            *J_current = *J_current - Jcalc;
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
            *branch = *branch + helpedList[*index] + 1;
            helpedList[*index] = 0;
            location[*index] = *branch;
        } else {
            *J_current = *J_current - Jcalc;
        TFLOOP2:
            while (*branch + helpedList[*index] >= GATESIZE && *index > indextemp) {
                location[*index] = 0;
                helpedList[*index] = 0;
                *J_current = *J_current - J_visited[*index];
                *index = *index - 1;
                *branch = location[*index];
                for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                    xn_current[i] = xn_visited[*index][i];
                }
            }

            *branch = *branch + helpedList[*index] + 1;
            helpedList[*index] = 0;
            location[*index] = *branch;
        }
        if (location[assignmentbegintemp] == assignmenttemp) {
            *state = 2;
            *index = -1;
            *branch = -1;
            for (ap_int_4 i = 0; i < HORIZON; i++)  // set location to be zero
            {
#pragma HLS UNROLL
                location[i] = -1;
            }
            *J_current = -1;
            for (ap_int_4 i = 0; i < HORIZON; i++) {// set helpedList to be zero

#pragma HLS UNROLL
                helpedList[i] = 0;
            }

            return;
        }
    } else {
        if (*J_current < *Jmin) {
            *index = *index + 1;
            J_visited[*index] = Jcalc;
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_visited[*index][i] = xn_current[i];
            }

            *branch = 0;
            location[*index] = 0;
        } else {
            if (*branch + helpedList[*index] < GATESIZE) {
                *J_current = *J_current - Jcalc;
                for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                    xn_current[i] = xn_visited[*index][i];
                }
                *branch = *branch + helpedList[*index] + 1;
                helpedList[*index] = 0;
                location[*index] = *branch;
            } else {
                *J_current = *J_current - Jcalc;
TFLOOP1:
                while (*branch + helpedList[*index] >= GATESIZE && *index > indextemp) {
#pragma HLS PIPELINE II=2

                    location[*index] = 0;
                    helpedList[*index] = 0;
                    *J_current = *J_current - J_visited[*index];
                    *index = *index - 1;
                    *branch = location[*index];
                    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                        xn_current[i] = xn_visited[*index][i];
                    }
                }

                *branch = *branch + helpedList[*index] + 1;
                helpedList[*index] = 0;
                location[*index] = *branch;
            }
            if (location[assignmentbegintemp] == assignmenttemp) {
                *state = 2;
                *index = -1;
                *branch = -1;
                for (ap_int_4 i = 0; i < HORIZON; i++) {
#pragma HLS UNROLL
                    location[i] = -1;
                }
                *J_current = -1;
                for (ap_int_4 i = 0; i < HORIZON; i++) {// set helpedList to be zero
#pragma HLS UNROLL
                    helpedList[i] = 0;
                }

                return;
            }
        }
    }



}





void MPCworkstate(float_sp *Jmin, float16_t *CalcNum, ap_int_4 *nextgate, ap_int_4 *state, float16_t xn_current[],
                  float16_t xn_visited[][XNSIZE],
                  ap_int_4 *index, const ap_int_4 &INIT_index, ap_int_4 *branch, const ap_int_4 &INIT_branch,
                  ap_int_4 location[],
                  float_sp *J_current, float_sp J_visited[],
                  ap_int_4 helpedList[], const ap_int_4 &assignmentList, const ap_int_2 prestate[],
                  float16_t xref[], float16_t U_SET[][64], ap_int_2 GATE[][6],
                  float16_t v[],
                  APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
                  APFIX_16_QswConst_MOS Q_switchConst_MOS,
                  APFIX_16_Qcur Q_currentlim, float16_t CL) {
// STEP 1: Pruning
// If J_current is larger than Jmin, No reason to go to deeper level or move in same level.
    if (*J_current >= *Jmin) {
//        cout << "in to STEP1" << endl;
        while (*J_current >= *Jmin && *index > 0) {
#pragma HLS PIPELINE off
            location[*index] = 0;
            *J_current = *J_current - J_visited[*index];
            *index = *index - 1;
            *branch = location[*index];
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
        }

        // if this level have helper larger than gatesize
        while (*branch + helpedList[*index] >= GATESIZE && *index > 0) {
#pragma HLS PIPELINE off
            location[*index] = 0;
            helpedList[*index] = 0;

            *J_current = *J_current - J_visited[*index];
            *index = *index - 1;
            *branch = location[*index];

            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
        }


// move to new position
        *branch = *branch + helpedList[*index] + 1;
        helpedList[*index] = 0;
        location[*index] = *branch;

// check finish assginment
        if (location[0] == assignmentList) {
            *state = 2;
            *index = -1;
            *branch = -1;

            for (ap_int_4 i = 0; i < HORIZON; i++) // set location to be zero
            {
#pragma HLS UNROLL
                location[i] = -1;
            }

            *J_current = -1;

            for (ap_int_4 i = 0; i < HORIZON; i++) // set helpedList to be zero
            {
#pragma HLS UNROLL
                helpedList[i] = 0;
            }
        }
        return;
    }

// STEP 2: Calculate state-space function and cost value for new J_current
    *CalcNum = *CalcNum + 1;  // count the total calcNum

    float16_t u[XNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=u
    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
        u[i] = U_SET[i][location[*index]];
    }

    ap_int_2 previous_state[UNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=previous_state
    if (*index == 0) {
        for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
            previous_state[i] = prestate[i];
        }
    } else {
        for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
            previous_state[i] = GATE[location[*index - 1]][i];
        }
    }

    ap_int_2 current_state[UNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=current_state
    for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
        current_state[i] = GATE[location[*index]][i];
    }

    statespace(xn_current, u, v);


    float_sp Jcalc = JcalcValue(xref, xn_current, previous_state, current_state,
                                Q_quad, Q_quad_mos, Q_switchConst_IGBT, Q_switchConst_MOS, Q_currentlim, CL);

    *J_current = *J_current + Jcalc;


// STEP 3: Determine the next location
    if (*index == HORIZON - 1) {
        if (*J_current < *Jmin) {
            *Jmin = *J_current;
            *nextgate = location[0];
        }
        if (*branch + helpedList[*index] < GATESIZE) {
            *J_current = *J_current - Jcalc;
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
            *branch = *branch + helpedList[*index] + 1;
            helpedList[*index] = 0;
            location[*index] = *branch;
        } else {
            *J_current = *J_current - Jcalc;
            while (*branch + helpedList[*index] >= GATESIZE && *index > 0) {
#pragma HLS PIPELINE off
                location[*index] = 0;
                helpedList[*index] = 0;
                *J_current = *J_current - J_visited[*index];
                *index = *index - 1;
                *branch = location[*index];
                for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                    xn_current[i] = xn_visited[*index][i];
                }
            }

            *branch = *branch + helpedList[*index] + 1;
            helpedList[*index] = 0;
            location[*index] = *branch;
        }
        if (location[0] == assignmentList) {
            *state = 2;
            *index = -1;
            *branch = -1;
            for (ap_int_4 i = 0; i < HORIZON; i++)  // set location to be zero
            {
#pragma HLS UNROLL
                location[i] = -1;
            }
            *J_current = -1;
            for (ap_int_4 i = 0; i < HORIZON; i++) {// set helpedList to be zero

#pragma HLS UNROLL
                helpedList[i] = 0;
            }

            return;
        }
    } else {
        if (*J_current < *Jmin) {
            *index = *index + 1;
            J_visited[*index] = Jcalc;
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_visited[*index][i] = xn_current[i];
            }

            *branch = 0;
            location[*index] = 0;
        } else {
            if (*branch + helpedList[*index] < GATESIZE) {
                *J_current = *J_current - Jcalc;
                for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                    xn_current[i] = xn_visited[*index][i];
                }
                *branch = *branch + helpedList[*index] + 1;
                helpedList[*index] = 0;
                location[*index] = *branch;
            } else {
                *J_current = *J_current - Jcalc;
 // if this level have helper larger than gatesize
                    while (*branch + helpedList[*index] >= GATESIZE && *index > 0) {
#pragma HLS PIPELINE off
                    location[*index] = 0;
                    helpedList[*index] = 0;
                    *J_current = *J_current - J_visited[*index];
                    *index = *index - 1;
                    *branch = location[*index];
                    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                        xn_current[i] = xn_visited[*index][i];
                    }
                }

                *branch = *branch + helpedList[*index] + 1;
                helpedList[*index] = 0;
                location[*index] = *branch;
            }
            if (location[0] == assignmentList) {
                *state = 2;
                *index = -1;
                *branch = -1;
                for (ap_int_4 i = 0; i < HORIZON; i++) {
#pragma HLS UNROLL
                    location[i] = -1;
                }
                *J_current = -1;
                for (ap_int_4 i = 0; i < HORIZON; i++) {// set helpedList to be zero
#pragma HLS UNROLL
                    helpedList[i] = 0;
                }

                return;
            }
        }
    }

}


void MPChelpstate(float_sp *Jmin, float16_t *CalcNum, ap_int_4 *nextgate, ap_int_4 *state, float16_t xn_current[],
                  float16_t xn_visited[][XNSIZE],
                  ap_int_4 *index, const ap_int_4 &INIT_index, ap_int_4 *branch, const ap_int_4 &INIT_branch,
                  ap_int_4 location[],
                  float_sp *J_current, float_sp J_visited[],
                  ap_int_4 helpedList[], const ap_int_4 &assignmentList, const ap_int_2 prestate[],
                  float16_t xref[], float16_t U_SET[][64], ap_int_2 GATE[][6],
                  float16_t v[],
                  APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
                  APFIX_16_QswConst_MOS Q_switchConst_MOS,
                  APFIX_16_Qcur Q_currentlim, float16_t CL) {
// STEP 1: Pruning
// If J_current is larger than Jmin, No reason to go to deeper level or move in same level.

    if (*J_current >= *Jmin) {
//        cout << "in to STEP1" << endl;
        while (*J_current >= *Jmin && *index > INIT_index) {
#pragma HLS PIPELINE off
            location[*index] = 0;
            *J_current = *J_current - J_visited[*index];
            *index = *index - 1;
            *branch = location[*index];
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
        }

        // if this level have helper larger than gatesize
        while (*branch + helpedList[*index] >= GATESIZE && *index > INIT_index) {
            location[*index] = 0;
            *J_current = *J_current - J_visited[*index];
            *index = *index - 1;
            *branch = location[*index];
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
        }

// move to new position
        *branch = *branch + helpedList[*index] + 1;
        helpedList[*index] = 0;
        location[*index] = *branch;

// check finish assginment
        if (location[INIT_index] == INIT_branch + 1) {
            *state = 2;
            *index = -1;
            *branch = -1;

            for (ap_int_4 i = 0; i < HORIZON; i++) // set location to be zero
            {
#pragma HLS UNROLL
                location[i] = -1;
            }

            *J_current = -1;

            for (ap_int_4 i = 0; i < HORIZON; i++) // set helpedList to be zero
            {
#pragma HLS UNROLL
                helpedList[i] = 0;
            }
        }
        return;
    }


// STEP 2: Calculate state-space function and cost value for new J_current
    *CalcNum = *CalcNum + 1;  // count the total calcNum

    float16_t u[XNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=u
    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
        u[i] = U_SET[i][location[*index]];
    }

    ap_int_2 previous_state[UNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=previous_state
    if (*index == 0) {
        for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
            previous_state[i] = prestate[i];
        }
    } else {
        for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
            previous_state[i] = GATE[location[*index - 1]][i];
        }
    }

    ap_int_2 current_state[UNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=current_state
    for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
        current_state[i] = GATE[location[*index]][i];
    }

    statespace(xn_current, u, v);


    float_sp Jcalc = JcalcValue(xref, xn_current, previous_state, current_state,
                                Q_quad, Q_quad_mos, Q_switchConst_IGBT, Q_switchConst_MOS, Q_currentlim, CL);

    *J_current = *J_current + Jcalc;


// STEP 3: Determine the next location
    if (*index == HORIZON - 1) {
        if (*J_current < *Jmin) {
            *Jmin = *J_current;
            *nextgate = location[0];
        }
        if (*branch + helpedList[*index] < GATESIZE) {
            *J_current = *J_current - Jcalc;
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_current[i] = xn_visited[*index][i];
            }
            *branch = *branch + helpedList[*index] + 1;
            helpedList[*index] = 0;
            location[*index] = *branch;
        } else {
            *J_current = *J_current - Jcalc;
            while (*branch + helpedList[*index] >= GATESIZE && *index > INIT_index) {
                location[*index] = 0;
                helpedList[*index] = 0;
                *J_current = *J_current - J_visited[*index];
                *index = *index - 1;
                *branch = location[*index];
                for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                    xn_current[i] = xn_visited[*index][i];
                }
            }
            *branch = *branch + helpedList[*index] + 1;
            helpedList[*index] = 0;
            location[*index] = *branch;
        }
        if (location[INIT_index] == INIT_branch + 1) {
            *state = 2;
            *index = -1;
            *branch = -1;
            for (ap_int_4 i = 0; i < HORIZON; i++)  // set location to be zero
            {
#pragma HLS UNROLL
                location[i] = -1;
            }
            *J_current = -1;
            for (ap_int_4 i = 0; i < HORIZON; i++) {// set helpedList to be zero
#pragma HLS UNROLL
                helpedList[i] = 0;
            }
            return;
        }

    } else {
        if (*J_current < *Jmin) {
            *index = *index + 1;
            J_visited[*index] = Jcalc;
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_visited[*index][i] = xn_current[i];
            }
            *branch = 0;
            location[*index] = 0;

        } else {
            if (*branch + helpedList[*index] < GATESIZE) {
                *J_current = *J_current - Jcalc;
                for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                    xn_current[i] = xn_visited[*index][i];
                }
                *branch = *branch + helpedList[*index] + 1;
                helpedList[*index] = 0;
                location[*index] = *branch;
            } else {
                *J_current = *J_current - Jcalc;

                while (*branch + helpedList[*index] >= GATESIZE && *index > INIT_index) {
                    location[*index] = 0;
                    helpedList[*index] = 0;
                    *J_current = *J_current - J_visited[*index];
                    *index = *index - 1;
                    *branch = location[*index];
                    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                        xn_current[i] = xn_visited[*index][i];
                    }
                }
                *branch = *branch + helpedList[*index] + 1;
                helpedList[*index] = 0;
                location[*index] = *branch;
            }
            if (location[INIT_index] == INIT_branch + 1) {
                *state = 2;
                *index = -1;
                *branch = -1;
                for (ap_int_4 i = 0; i < HORIZON; i++) {
#pragma HLS UNROLL
                    location[i] = -1;
                }
                *J_current = -1;
                for (ap_int_4 i = 0; i < HORIZON; i++) {// set helpedList to be zero
#pragma HLS UNROLL
                    helpedList[i] = 0;
                }

                return;
            }
        }
    }

}

void MPCthread(float_sp *Jmin, float16_t *CalcNum, ap_int_4 *nextgate, ap_int_4 *state, float16_t xn_current[],
               float16_t xn_visited[][XNSIZE],
               ap_int_4 *index, ap_int_4 INIT_index, ap_int_4 *branch, ap_int_4 INIT_branch, ap_int_4 location[],
               float_sp *J_current, float_sp J_visited[],
               ap_int_4 helpedList[], ap_int_4 assignmentList, ap_int_4 helper_assignment_number,
               float16_t xref[], float16_t v[], const ap_int_2 prestate[UNSIZE],
               APFIX_16_Qquad Q_quad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT Q_switchConst_IGBT,
               APFIX_16_QswConst_MOS Q_switchConst_MOS,
               APFIX_16_Qcur Q_currentlim) {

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

    ap_int_2 GATE[8][3] = {{0, 0, 0},
                           {1, 0, 0},
                           {0, 1, 0},
                           {1, 1, 0},
                           {0, 0, 1},
                           {1, 0, 1},
                           {0, 1, 1},
                           {1, 1, 1}};

#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=GATE
#pragma HLS RESOURCE variable=GATE[0] core=RAM_1P_BRAM
#pragma HLS RESOURCE variable=GATE[1] core=RAM_1P_BRAM
#pragma HLS RESOURCE variable=GATE[2] core=RAM_1P_BRAM
//#pragma HLS RESOURCE variable=GATE[3] core=RAM_1P_BRAM
//#pragma HLS RESOURCE variable=GATE[4] core=RAM_1P_BRAM
//#pragma HLS RESOURCE variable=GATE[5] core=RAM_1P_BRAM

//    float16_h_t A[5][5] = {{1, 0, 0, 0, 0},
//                           {0, 1, 0, 0, 0},
//                           {0, 0, 1, 0, 0},
//                           {0, 0, 0, 1, 0},
//                           {0, 0, 0, 0, 1}};
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=A
//    float16_h_t B[5][6] = {{0.0191,  0.0955, 0,       0,      0,       0},
//                           {-0.0955, 0.0191, 0,       0,      0,       0},
//                           {0,       0,      0.0191,  0.0955, 0,       0},
//                           {0,       0,      -0.0955, 0.0191,  0,       0},
//                           {0,       0,      0,       0,      -0.0033, 0.0033}};
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=B
//    float16_h_t E[5][2] = {{-0.1146, 0},
//                           {-0.0955, 0},
//                           {0,       -0.1146},
//                           {0,       -0.0955},
//                           {0,       0}};
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=E



//    float16_h_t Qquad[5] = {Q_quad, Q_quad_mos, Q_quad, Q_quad_mos, Q_quad_mos};  // For i 1500 * 1500
//    float16_t Qswitch[6] = {0, 0, 0, 0, 0, 0};
//    float16_t QswitchConst[6] = {Q_switchConst_IGBT, Q_switchConst_IGBT, Q_switchConst_IGBT, 0, 0, 0}; //For each 500
//    float16_t Qcurrentlim[6] = {0, 0, 0, 8000, 8000, 8000}; // For each 1000


    float16_t CL = 22;
//    float16_t prestate[6] = {0, 0, 0, 0, 0, 0};

//    float16_h_t Qquad[5] = {1, 0.001,1,0.001,0.001};
//    float16_t Qswitch[6] = {500,500,500,0,0,0};
//    float16_t QswitchConst[6] = {10, 10, 10, 0, 0, 0}; //For each 500
//    float16_t Qcurrentlim[5] = {0,1000,0,1000,1000};

//    if (*state == 0) {
//        MPCworkstate(Jmin, CalcNum, nextgate, state, xn_current, xn_visited,
//                     index, INIT_index, branch, INIT_branch, location,
//                     J_current, J_visited,
//                     helpedList, assignmentList, prestate,
//                     xref, U_SET, GATE,
//                     v,
//                     Q_quad, Q_quad_mos, Q_switchConst_IGBT, Q_switchConst_MOS, Q_currentlim, CL);
//    } else if (*state == 1) {
//        MPChelpstate(Jmin, CalcNum, nextgate, state, xn_current, xn_visited,
//                     index, INIT_index, branch, INIT_branch, location,
//                     J_current, J_visited,
//                     helpedList, assignmentList, prestate,
//                     xref, U_SET, GATE,
//                     v,
//                     Q_quad, Q_quad_mos, Q_switchConst_IGBT, Q_switchConst_MOS, Q_currentlim, CL);
//    }
        if (*state == 0 or *state == 1) {
            ThreadPE(Jmin, CalcNum, nextgate, state, xn_current, xn_visited,
                     index, INIT_index, branch, INIT_branch, location,
                     J_current, J_visited,
                     helpedList, assignmentList, helper_assignment_number,prestate,
                     xref, U_SET, GATE,
                     v,
                     Q_quad, Q_quad_mos, Q_switchConst_IGBT, Q_switchConst_MOS, Q_currentlim, CL);
        }
}


bool MPCendCondition(ap_int_4 states[THREADNUM]) {
    float16_t defaultstates = 2;
    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS UNROLL
        if (states[i] != defaultstates) {
            return true;
        }
    }
    return false;
}


void MPCallocate_0627(ap_int_4 states[], float16_t xn_currents[][XNSIZE], float16_t xn_visiteds[][HORIZON][XNSIZE],
                      ap_int_4 indexs[], ap_int_4 INIT_indexs[], ap_int_4 branchs[], ap_int_4 INIT_branchs[],
                      ap_int_4 locations[][HORIZON],
                      float_sp J_currents[], float_sp J_visiteds[][HORIZON],
                      ap_int_4 helpedLists[][HORIZON], ap_int_4 HelperQueue[THREADNUM], ap_int_4 assignmentLists[],
                      ap_int_4 getHelperList[THREADNUM], ap_int_4 getWokerList[THREADNUM], ap_int_4 *helper_number,
                      ap_int_4 *worker_task_total_number
) {


    // create local memeory
// MODIFY GETHELPERLIST_BUFFER BEGIN
ap_int_4 getHelperList_buffer[THREADNUM] = {-1, -1, -1, -1, -1, -1, -1, -1};
// MODIFY GETHELPERLIST_BUFFER END
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=getHelperList_buffer
#pragma HLS RESOURCE variable=getHelperList_buffer core=RAM_2P_BRAM
// MODIFY GETWORKERLIST_BUFFER BEGIN
ap_int_4 getWokerList_buffer[THREADNUM] = {-1, -1, -1, -1, -1, -1, -1, -1};
// MODIFY GETWORKERLIST_BUFFER END
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=getWokerList_buffer
#pragma HLS RESOURCE variable=getWokerList_buffer core=RAM_2P_BRAM

    ap_int_4 i = 0;
    ap_int_4 j = 0;

    ap_int_4 helper_number_buffer = 0;
    ap_int_4 worker_task_total_number_buffer = 0;

    ap_int_4 states_buffer[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=states_buffer
//#pragma HLS RESOURCE variable=states_buffer core=RAM_2P_BRAM

    ap_int_4 branchs_buffer[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=branchs_buffer
//#pragma HLS RESOURCE variable=branchs_buffer core=RAM_2P_BRAM

    ap_int_4 helpedLists_buffer[THREADNUM][HORIZON];
#pragma HLS ARRAY_PARTITION dim=2 type=complete variable=helpedLists_buffer
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=helpedLists_buffer

    ap_int_4 indexs_buffer[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=indexs_buffer
//#pragma HLS RESOURCE variable=indexs_buffer core=RAM_2P_BRAM

    ap_int_4 assignmentLists_buffer[THREADNUM];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=assignmentLists_buffer
//#pragma HLS RESOURCE variable=assignmentLists_buffer core=RAM_2P_BRAM

    states_buffer:
    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
#pragma HLS UNROLL
        states_buffer[k] = states[k];
    }
    branchs_buffer:
    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
#pragma HLS UNROLL
        branchs_buffer[k] = branchs[k];
    }
    indexs_buffer:
    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
#pragma HLS UNROLL
        indexs_buffer[k] = indexs[k];
    }
    assignmentLists_buffer:
    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
#pragma HLS UNROLL
        assignmentLists_buffer[k] = assignmentLists[k];
    }
    helpedLists_buffer1:
    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
#pragma HLS UNROLL
        helpedLists_buffer2:
        for (ap_int_4 l = 0; l < HORIZON; ++l) {
#pragma HLS UNROLL
            helpedLists_buffer[k][l] = helpedLists[k][l];
        }
    }

// get helper
    getHelperList_buffer:
    for (ap_int_4 QueueIndex = 0; QueueIndex < THREADNUM; ++QueueIndex) {
#pragma HLS UNROLL
        if (states_buffer[QueueIndex] == 2) {
            getHelperList_buffer[QueueIndex] = QueueIndex;
//            helper_number_buffer += 1;
        }
// get worker
        getWorkerList_buffer:
        ap_int_4 t1 = branchs_buffer[QueueIndex] + helpedLists_buffer[QueueIndex][indexs[QueueIndex]];
        ap_int_4 t2 = assignmentLists_buffer[QueueIndex] - t1 - 1;
        if (states_buffer[QueueIndex] == 0 && t1 < GATESIZE) {
            if (indexs_buffer[QueueIndex] == 0) { // if it is in the 0 level
                main_if3:
                getWokerList_buffer[QueueIndex] = t2;
//                worker_task_total_number_buffer += t2;
/*                ap_int_4 t2 = branchs_buffer[QueueIndex] + helpedLists_buffer[QueueIndex][indexs_buffer[QueueIndex]];
                if ( t2 < assignmentLists_buffer[QueueIndex] - 1) {
                    ap_int_4 n = 0;
                    n = assignmentLists_buffer[QueueIndex] - branchs_buffer[QueueIndex] -
                            helpedLists_buffer[QueueIndex][indexs_buffer[QueueIndex]] - 1;
                    ap_int_4 temp = 0;
                    main_if4:
                    if (j + n < THREADNUM) {
                        temp = j + n;
                        ifgbwriteloop1:
                        for (ap_int_4 k = j; k < temp; ++k) {
//#pragma HLS PIPELINE
                            getWokerList_buffer[k] = QueueIndex;
                        }
                        j = temp;
                    } else {
                        temp = THREADNUM;
                        ifgbwriteloop2:
                        for (ap_int_4 k = j; k < temp; ++k) {
//#pragma HLS PIPELINE
                            getWokerList_buffer[k] = QueueIndex;
                        }
                        break;
                    }
                }*/
            } else {
                getWokerList_buffer[QueueIndex] = GATESIZE - t1;
//                worker_task_total_number_buffer += GATESIZE - t1;
// test
/*                ap_int_4 n = GATESIZE - branchs_buffer[QueueIndex] -
                             helpedLists_buffer[QueueIndex][indexs_buffer[QueueIndex]];
                ap_int_4 temp = 0;
                if (j + n < THREADNUM) {
                    temp = j + n;
                    elsegbwriteloop1:
                    for (ap_int_4 k = j; k < temp; ++k) {
#pragma HLS PIPELINE
                        getWokerList_buffer[k] = QueueIndex;
                    }
                    j = temp;
                } else {
                    temp = THREADNUM;
                    elsegbwriteloop2:
                    for (ap_int_4 k = j; k < temp; ++k) {
#pragma HLS PIPELINE
                        getWokerList_buffer[k] = QueueIndex;
                    }
                    break;
                }*/
            }
        }
// Loop two for helper helps helper
/*        if (states_buffer[QueueIndex] == 1 &&
            branchs_buffer[QueueIndex] + helpedLists_buffer[QueueIndex][indexs[QueueIndex]] < GATESIZE) {
            ap_int_4 n = GATESIZE - branchs_buffer[QueueIndex] - helpedLists_buffer[QueueIndex][indexs_buffer[QueueIndex]];
            ap_int_4 temp = 0;
            if (j + n < THREADNUM) {
                temp = j + n;
                for (ap_int_4 k = j; k < temp; ++k) {
//#pragma HLS UNROLL
                    getWokerList_buffer[k] = QueueIndex;
                }
                j = temp;
            } else {
                temp = THREADNUM;
                for (ap_int_4 k = j; k < temp; ++k) {
//#pragma HLS UNROLL
                    getWokerList_buffer[k] = QueueIndex;
                }
                break;
            }*/

    }

    // write output
    write_getHelperList:
    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
#pragma HLS UNROLL
        getHelperList[k] = getHelperList_buffer[k];
//    }
//    write_getWokerList:
//    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
//#pragma HLS UNROLL
        getWokerList[k] = getWokerList_buffer[k];
    }

    *helper_number = helper_number_buffer;
    *worker_task_total_number = worker_task_total_number_buffer;


}

void matchFunction_0627(ap_int_4 states[THREADNUM], float16_t xn_currents[THREADNUM][XNSIZE],
                        float16_t xn_visiteds[][HORIZON][XNSIZE],
                        ap_int_4 indexs[THREADNUM], ap_int_4 INIT_indexs[], ap_int_4 branchs[], ap_int_4 INIT_branchs[],
                        ap_int_4 locations[THREADNUM][HORIZON],
                        float_sp J_currents[THREADNUM], float_sp J_visiteds[][HORIZON],
                        ap_int_4 helpedLists[THREADNUM][HORIZON], ap_int_4 HelperQueue[THREADNUM],
                        ap_int_4 assignmentLists[],
                        ap_int_4 getHelperList[THREADNUM], ap_int_4 getWokerList[THREADNUM], ap_int_4 *helper_number,
                        ap_int_4 *worker_task_total_number, ap_int_4 helper_assignment_numbers[THREADNUM], ap_int_4 helper_task_div_number) {
// MODIFY GETHELPERLIST_BUFFER BEGIN
ap_int_4 getHelperList_buffer[THREADNUM] = {-1, -1, -1, -1, -1, -1, -1, -1};
// MODIFY GETHELPERLIST_BUFFER END
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=getHelperList_buffer
// MODIFY GETWORKERLIST_BUFFER BEGIN
ap_int_4 getWokerList_buffer[THREADNUM] = {-1, -1, -1, -1, -1, -1, -1, -1};
// MODIFY GETWORKERLIST_BUFFER END
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=getWokerList_buffer
//    ap_int_4 helpList_buffer[THREADNUM] = {0,0,0,0,0,0};
//#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=helplist_buffer

    ap_int_4 helper_pointer = 0;
    ap_int_4 worker_pointer = 0;
//    ap_int_4 helper_task_div_number = 4;

    // read input
    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
#pragma HLS UNROLL
        getHelperList_buffer[k] = getHelperList[k];
    }
    for (ap_int_4 k = 0; k < THREADNUM; ++k) {
#pragma HLS UNROLL
        getWokerList_buffer[k] = getWokerList[k];
    }

// MODIFY HELPNUMBER_BUFFER BEGIN
ap_int_4 helpnumber_buffer[THREADNUM] = {-1, -1, -1, -1, -1, -1, -1, -1};
// MODIFY HELPNUMBER_BUFFER END
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=helpnumber_buffer


//    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//#pragma HLS PIPELINE
//        while (worker_pointer < THREADNUM && getWokerList_buffer[worker_pointer] < helper_task_div_number) {
//            worker_pointer += 1;
//        }
//        if (getHelperList_buffer[i] != -1) {
//
//        }
//    }

    // vadd and write
    matchloop:
    for (ap_int_4 mem = 0; mem < THREADNUM; ++mem) {
#pragma HLS PIPELINE rewind
        while (worker_pointer < THREADNUM && getWokerList_buffer[worker_pointer] < helper_task_div_number) {
            worker_pointer += 1;
        }
        if (worker_pointer == THREADNUM) {
            break;
        }
        if (getHelperList_buffer[mem] != -1) {
            states[getHelperList_buffer[mem]] = 1;

            helpedLists[worker_pointer][indexs[worker_pointer]] += helper_task_div_number;
            helper_assignment_numbers[getHelperList_buffer[mem]] = helper_task_div_number;
            getWokerList_buffer[worker_pointer] -= helper_task_div_number;
            helpnumber_buffer[mem] = helpedLists[worker_pointer][indexs[worker_pointer]] - helper_task_div_number + 1;

            matchloo1:
            for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
                xn_currents[getHelperList_buffer[mem]][i] = xn_currents[worker_pointer][i];
            }
            matchloop2:
            for (ap_int_4 i = 0; i < HORIZON; ++i) {
#pragma HLS UNROLL
                matchloop3:
                for (ap_int_4 j = 0; j < XNSIZE; ++j) {
#pragma HLS UNROLL
                    xn_visiteds[getHelperList_buffer[mem]][i][j] = xn_visiteds[worker_pointer][i][j];
                }
            }

            indexs[getHelperList_buffer[mem]] = indexs[worker_pointer];
            INIT_indexs[getHelperList_buffer[mem]] = indexs[worker_pointer];

//            branchs[getHelperList_buffer[mem]] = branchs[getWokerList_buffer[mem]] + helpedLists[getWokerList_buffer[mem]][indexs[getWokerList_buffer[mem]]] + 1;
//            INIT_branchs[getHelperList_buffer[mem]] = branchs[getWokerList_buffer[mem]] + helpedLists[getWokerList_buffer[mem]][indexs[getWokerList_buffer[mem]]] + 1;

            branchs[getHelperList_buffer[mem]] = branchs[worker_pointer] + helpnumber_buffer[mem];
            INIT_branchs[getHelperList_buffer[mem]] = branchs[worker_pointer] + helpnumber_buffer[mem];

            matchloop4:
            for (ap_int_4 i = 0; i < HORIZON; ++i) {
#pragma HLS UNROLL
                locations[getHelperList_buffer[mem]][i] = locations[worker_pointer][i];
            }
//            locations[getHelperList_buffer[mem]][indexs[getHelperList_buffer[mem]]] =
//                    locations[getHelperList_buffer[mem]][indexs[getHelperList_buffer[mem]]] + helpedLists[getWokerList_buffer[mem]][indexs[getWokerList_buffer[mem]]] + 1;
            locations[getHelperList_buffer[mem]][indexs[getHelperList_buffer[mem]]] += helpnumber_buffer[mem];

            J_currents[getHelperList_buffer[mem]] = J_currents[worker_pointer];
            matchloop5:
            for (ap_int_4 i = 0; i < HORIZON; ++i) {
#pragma HLS UNROLL
                J_visiteds[getHelperList_buffer[mem]][i] = J_visiteds[worker_pointer][i];
            }
//            helpedLists[getWokerList_buffer[mem]][indexs[getWokerList_buffer[mem]]] += 1;

        }
    }

}


bool WorkerAllocationFrequency(ap_int_4 states[THREADNUM], ap_int_4 indexs[THREADNUM],ap_int_4 locations[][HORIZON], ap_int_4 helper_task_div_number) {
    ap_int_4 workerstates = 0;
    ap_int_4 idlestates = 2;
    bool helper_flag = false;
    bool worker_flag = false;

    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
#pragma HLS PIPELINE
        if (states[i] == workerstates) {
            worker_flag = true;
        } else if (states[i] == idlestates) {
            helper_flag = true;
        }

        if (helper_flag && worker_flag) {
            return true;
        }
    }
    return false;
}


//
//void MPCcollect(ap_int_4 states[], ap_int_4 HelperQueue[THREADNUM]) {
//    ap_int_4 idlestate = 2;
//    for (ap_int_4 i = 0; i < THREADNUM; ++i) {
//#pragma HLS UNROLL
//        if (states[i] == idlestate) {
//            HelperQueue[i] = 2;
//        }
//    }
//}


void SimplifyCal(float_sp *Jmin, ap_int_4 *nextgate, ap_int_4 location[HORIZON],
                 const ap_int_2 prestate[UNSIZE],
                 float16_t xref[XNSIZE], float16_t U_SET[XNSIZE][8], ap_int_2 GATE[][UNSIZE], float16_t x[XNSIZE],
                 float16_t v[XNSIZE], const ap_int_4 &assignmentList,
                 APFIX_16_Qquad Qquad, APFIX_16_Qquadmos Q_quad_mos, APFIX_16_QswConst_IGBT QswitchConst_IGBT,
                 APFIX_16_QswConst_MOS QswitchConst_MOS,
                 APFIX_16_Qcur Qcurrentlim, float16_t CL) {


// STEP 2: Calculate state-space function and cost value for new J_current
//    *CalcNum = *CalcNum + 1;  // count the total calcNum
//    cout << " location " << location[0] << " " << location[1] << endl;
    ap_int_4 index = 0;
    if (location[index] == assignmentList) {
        return;
    }


    float16_t u[XNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=u
    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
        u[i] = U_SET[i][location[index]];
    }


    ap_int_2 previous_state[UNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=previous_state
    for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
        previous_state[i] = prestate[i];
    }


    ap_int_2 current_state[UNSIZE];
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=current_state
    for (ap_int_4 i = 0; i < UNSIZE; ++i) {
#pragma HLS UNROLL
        current_state[i] = GATE[location[index]][i];
    }


    float16_t xn_currentNew[XNSIZE] = {0, 0, 0, 0, 0};
#pragma HLS ARRAY_PARTITION dim=1 type=complete variable=xn_currentNew
    for (ap_int_4 i = 0; i < XNSIZE; ++i) {
#pragma HLS UNROLL
        xn_currentNew[i] = x[i];
    }

    statespace(xn_currentNew, u, v);

    float_sp Jcalc = JcalcValue(xref, xn_currentNew, previous_state, current_state,
                                Qquad, Q_quad_mos, QswitchConst_IGBT, QswitchConst_MOS, Qcurrentlim, CL);


    if (Jcalc < *Jmin) {
        *Jmin = Jcalc;
        *nextgate = location[0];
    }
//    cout << " location " << Jcalc << " " << *Jmin << endl;
//    cout << " location " << location[0] << " " << location[1] << endl;

    location[index] = location[index] + 1;
    if (location[index] == assignmentList) {
        return;
    }


}

