// AI-assisted reconstruction from GR8E69. See docs/Matrix.md.
// This local view keeps the observed startup constructors scoped to these
// two static matrices. Other units model their own initialization checks.
class CMatrix {
public:
    float row[4][4];

    void TibToMOHFL();
    static int s_ClassInit;
    static CMatrix s_TempMat;
    static void InitClass();
    void GetSlot(unsigned int);

    CMatrix() {
        if (!s_ClassInit)
            InitClass();
    }
    explicit CMatrix(unsigned int slot) {
        if (!s_ClassInit)
            InitClass();
        GetSlot(slot);
    }
};

int CMatrix::s_ClassInit = 0;
CMatrix CMatrix::s_TempMat;
static CMatrix _Mat_Unit(0);

void CMatrix::TibToMOHFL() {
    row[0][0] = -row[0][0];
    row[0][1] = -row[0][1];
    row[0][2] = -row[0][2];
    float x = row[1][0];
    row[1][0] = row[2][0];
    row[2][0] = x;
    float y = row[1][1];
    row[1][1] = row[2][1];
    row[2][1] = y;
    float z = row[1][2];
    row[1][2] = row[2][2];
    row[2][2] = z;
}
