#include <math.h>

OPENCALF void dummycomputation(int sleepMorte)
{
        double quota, teta, satur, psi = 734, k, uno_su_dqdh; //
        double n1 = 1.982, moist_cont;
        double denom_pow, denompow_uno, denompow_due, denompow_tre;
        double exp_c, exp_d, satur_expc, satur_expd; //
        double volume, moist_print;
        int i, Ymid, n;
        double convergence;
        double teta_start, denom_pow_start, moist_diff;
        double temp_value;

        double alfa = 0.0334;
        double tetas = 0.368;
        double tetar = 0.102;
        double ks = 0.009154;

        for (int qaz = 0; qaz < sleepMorte; qaz++)
        {
                denompow_uno = pow(alfa * (-psi), (1 - n1));
                denompow_due = pow(alfa * (-psi), n1);
                denompow_tre = pow((1 / (1 + denompow_due)), (1 / n1 - 2));
                uno_su_dqdh = (denompow_uno / (alfa * (n1 - 1) * (tetas - tetar))) * denompow_tre;

                denom_pow = pow(alfa * (-psi), n);
                teta = tetar + ((tetas - tetar) * pow((1 / (1 + denom_pow)), (1 - 1 / n1)));
                denom_pow_start = pow(alfa * (734), n1);
                teta_start = tetar + ((tetas - tetar) * pow((1 / (1 + denom_pow_start)), (1 - 1 / n1)));
                moist_cont = teta / tetas;
                moist_diff = moist_cont - teta_start / tetas;

                satur = (teta - tetar) / (tetas - tetar);
                exp_c = n1 / (n1 - 1);
                satur_expc = pow(satur, exp_c);
                exp_d = 1 - (1 / n1);
                satur_expd = pow((1 - satur_expc), exp_d);
                k = ks * pow(satur, 0.5) * pow((1 - satur_expd), 2);
        }
}
