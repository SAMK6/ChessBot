#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "../src/core/BitBoard.h"


int main(int argc, char** argv){


    // first we have to check that the popcount works

    int wrong = 0;

    printf("\nTESTING SQUARE AND SQUARENUM DEFINITIONS\n");


    if(H1 != 1ull << H1num){
        printf("Square definition wrong: H1\n");
        wrong ++;
    }

    if(G1 != 1ull << G1num){
        printf("Square definition wrong: G1\n");
        wrong ++;
    }

    if(F1 != 1ull << F1num){
        printf("Square definition wrong: F1\n");
        wrong ++;
    }

    if(E1 != 1ull << E1num){
        printf("Square definition wrong: E1\n");
        wrong ++;
    }

    if(D1 != 1ull << D1num){
        printf("Square definition wrong: D1\n");
        wrong ++;
    }

    if(C1 != 1ull << C1num){
        printf("Square definition wrong: C1\n");
        wrong ++;
    }

    if(B1 != 1ull << B1num){
        printf("Square definition wrong: B1\n");
        wrong ++;
    }

    if(A1 != 1ull << A1num){
        printf("Square definition wrong: A1\n");
        wrong ++;
    }




    if(H2 != 1ull << H2num){
        printf("Square definition wrong: H2\n");
        wrong ++;
    }

    if(G2 != 1ull << G2num){
        printf("Square definition wrong: G2\n");
        wrong ++;
    }

    if(F2 != 1ull << F2num){
        printf("Square definition wrong: F2\n");
        wrong ++;
    }

    if(E2 != 1ull << E2num){
        printf("Square definition wrong: E2\n");
        wrong ++;
    }

    if(D2 != 1ull << D2num){
        printf("Square definition wrong: D2\n");
        wrong ++;
    }

    if(C2 != 1ull << C2num){
        printf("Square definition wrong: C2\n");
        wrong ++;
    }

    if(B2 != 1ull << B2num){
        printf("Square definition wrong: B2\n");
        wrong ++;
    }

    if(A2 != 1ull << A2num){
        printf("Square definition wrong: A2\n");
        wrong ++;
    }




    if(H3 != 1ull << H3num){
        printf("Square definition wrong: H3\n");
        wrong ++;
    }

    if(G3 != 1ull << G3num){
        printf("Square definition wrong: G3\n");
        wrong ++;
    }

    if(F3 != 1ull << F3num){
        printf("Square definition wrong: F3\n");
        wrong ++;
    }

    if(E3 != 1ull << E3num){
        printf("Square definition wrong: E3\n");
        wrong ++;
    }

    if(D3 != 1ull << D3num){
        printf("Square definition wrong: D3\n");
        wrong ++;
    }

    if(C3 != 1ull << C3num){
        printf("Square definition wrong: C3\n");
        wrong ++;
    }

    if(B3 != 1ull << B3num){
        printf("Square definition wrong: B3\n");
        wrong ++;
    }

    if(A3 != 1ull << A3num){
        printf("Square definition wrong: A3\n");
        wrong ++;
    }




    if(H4 != 1ull << H4num){
        printf("Square definition wrong: H4\n");
        wrong ++;
    }

    if(G4 != 1ull << G4num){
        printf("Square definition wrong: G4\n");
        wrong ++;
    }

    if(F4 != 1ull << F4num){
        printf("Square definition wrong: F4\n");
        wrong ++;
    }

    if(E4 != 1ull << E4num){
        printf("Square definition wrong: E4\n");
        wrong ++;
    }

    if(D4 != 1ull << D4num){
        printf("Square definition wrong: D4\n");
        wrong ++;
    }

    if(C4 != 1ull << C4num){
        printf("Square definition wrong: C4\n");
        wrong ++;
    }

    if(B4 != 1ull << B4num){
        printf("Square definition wrong: B4\n");
        wrong ++;
    }

    if(A4 != 1ull << A4num){
        printf("Square definition wrong: A4\n");
        wrong ++;
    }


    if(H5 != 1ull << H5num){
        printf("Square definition wrong: H5\n");
        wrong ++;
    }

    if(G5 != 1ull << G5num){
        printf("Square definition wrong: G5\n");
        wrong ++;
    }

    if(F5 != 1ull << F5num){
        printf("Square definition wrong: F5\n");
        wrong ++;
    }

    if(E5 != 1ull << E5num){
        printf("Square definition wrong: E5\n");
        wrong ++;
    }

    if(D5 != 1ull << D5num){
        printf("Square definition wrong: D5\n");
        wrong ++;
    }

    if(C5 != 1ull << C5num){
        printf("Square definition wrong: C5\n");
        wrong ++;
    }

    if(B5 != 1ull << B5num){
        printf("Square definition wrong: B5\n");
        wrong ++;
    }
    
    if(A5 != 1ull << A5num){
        printf("Square definition wrong: A5\n");
        wrong ++;
    }
    



    if(H6 != 1ull << H6num){
        printf("Square definition wrong: H6\n");
        wrong ++;
    }
    
    if(G6 != 1ull << G6num){
        printf("Square definition wrong: G6\n");
        wrong ++;
    }
    
    if(F6 != 1ull << F6num){
        printf("Square definition wrong: F6\n");
        wrong ++;
    }
    
    if(E6 != 1ull << E6num){
        printf("Square definition wrong: E6\n");
        wrong ++;
    }
    
    if(D6 != 1ull << D6num){
        printf("Square definition wrong: D6\n");
        wrong ++;
    }
    
    if(C6 != 1ull << C6num){
        printf("Square definition wrong: C6\n");
        wrong ++;
    }
    
    if(B6 != 1ull << B6num){
        printf("Square definition wrong: B6\n");
        wrong ++;
    }
    
    if(A6 != 1ull << A6num){
        printf("Square definition wrong: A6\n");
        wrong ++;
    }
    



    if(H7 != 1ull << H7num){
        printf("Square definition wrong: H7\n");
        wrong ++;
    }
    
    if(G7 != 1ull << G7num){
        printf("Square definition wrong: G7\n");
        wrong ++;
    }
    
    if(F7 != 1ull << F7num){
        printf("Square definition wrong: F7\n");
        wrong ++;
    }
    
    if(E7 != 1ull << E7num){
        printf("Square definition wrong: E7\n");
        wrong ++;
    }
    
    if(D7 != 1ull << D7num){
        printf("Square definition wrong: D7\n");
        wrong ++;
    }
    
    if(C7 != 1ull << C7num){
        printf("Square definition wrong: C7\n");
        wrong ++;
    }
    
    if(B7 != 1ull << B7num){
        printf("Square definition wrong: B7\n");
        wrong ++;
    }
    
    if(A7 != 1ull << A7num){
        printf("Square definition wrong: A7\n");
        wrong ++;
    }
    



    if(H8 != 1ull << H8num){
        printf("Square definition wrong: H8\n");
        wrong ++;
    }
    
    if(G8 != 1ull << G8num){
        printf("Square definition wrong: G8\n");
        wrong ++;
    }
    
    if(F8 != 1ull << F8num){
        printf("Square definition wrong: F8\n");
        wrong ++;
    }
    
    if(E8 != 1ull << E8num){
        printf("Square definition wrong: E8\n");
        wrong ++;
    }
    
    if(D8 != 1ull << D8num){
        printf("Square definition wrong: D8\n");
        wrong ++;
    }
    
    if(C8 != 1ull << C8num){
        printf("Square definition wrong: C8\n");
        wrong ++;
    }
    
    if(B8 != 1ull << B8num){
        printf("Square definition wrong: B8\n");
        wrong ++;
    }
    
    if(A8 != 1ull << A8num){
        printf("Square definition wrong: A8\n");
        wrong ++;
    }
    
    printf("Incorrect Square definitions: %d\n\n", wrong);

}