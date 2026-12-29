Initial implementation was a naieve switch case, 12.375s
10712557591 loop iterations gives about 17 instructions per op

 Performance counter stats for 'taskset -c 0 ./bf mb.bf' (5 runs):

                 0      context-switches:u               #      0.0 cs/sec  cs_per_second
                 0      cpu-migrations:u                 #      0.0 migrations/sec  migrations_per_second
               217      page-faults:u                    #     17.6 faults/sec  page_faults_per_second  ( +-  0.34% )
         12,345.31 msec task-clock:u                     #      nan CPUs  CPUs_utilized         ( +-  0.56% )
       201,860,773      cpu_core/branch-misses/u         #      0.4 %  branch_miss_rate         ( +-  0.11% )  (99.99%)
    52,651,327,537      cpu_core/branches/u              #   4264.9 M/sec  branch_frequency     ( +-  0.00% )  (99.99%)
    54,970,208,492      cpu_core/cpu-cycles/u            #      4.5 GHz  cycles_frequency       ( +-  0.15% )  (99.99%)
   181,243,988,558      cpu_core/instructions/u          #      3.3 instructions  insn_per_cycle  ( +-  0.00% )  (99.99%)
         4,828,480      cpu_atom/branch-misses/u         #      9.1 %  branch_miss_rate         ( +-100.00% )  (0.00%)
       312,544,677      cpu_atom/branches/u              #     25.3 M/sec  branch_frequency     ( +- 28.84% )  (0.01%)
     3,147,125,325      cpu_atom/cpu-cycles/u            #      0.3 GHz  cycles_frequency       ( +- 26.81% )  (0.01%)
     1,463,748,866      cpu_atom/instructions/u          #      0.5 instructions  insn_per_cycle  ( +- 29.09% )  (0.01%)
 TopdownL1 (cpu_core) #      6.6 %  tma_bad_speculation
                                                         #     45.3 %  tma_frontend_bound       ( +-  0.12% )  (99.99%)
                                                         #      2.3 %  tma_backend_bound
                                                         #     45.8 %  tma_retiring             ( +-  0.29% )  (99.99%)
 TopdownL1 (cpu_atom) #     17.7 %  tma_bad_speculation      ( +- 41.61% )  (0.01%)
                                                         #     38.1 %  tma_backend_bound        ( +- 41.59% )  (0.01%)
                                                         #     21.3 %  tma_frontend_bound       ( +- 65.65% )  (0.00%)
                                                         #      nan %  tma_retiring             (0.00%)

      12.375980009 +- 0.062027347 seconds time elapsed  ( +-  0.50% )




Shift to consolidate like operations decreased total number by a large fraction
 Performance counter stats for 'taskset -c 0 ./bf mb.bf' (5 runs):

                 0      context-switches:u               #      0.0 cs/sec  cs_per_second
                 0      cpu-migrations:u                 #      0.0 migrations/sec  migrations_per_second
               227      page-faults:u                    #     30.6 faults/sec  page_faults_per_second  ( +-  0.26% )
          7,417.92 msec task-clock:u                     #      nan CPUs  CPUs_utilized         ( +-  0.71% )
       119,361,981      cpu_core/branch-misses/u         #      0.8 %  branch_miss_rate         ( +-  0.01% )
    14,469,825,730      cpu_core/branches/u              #   1950.7 M/sec  branch_frequency     ( +-  0.00% )
    32,976,861,823      cpu_core/cpu-cycles/u            #      4.4 GHz  cycles_frequency       ( +-  0.07% )
    63,342,719,853      cpu_core/instructions/u          #      1.9 instructions  insn_per_cycle  ( +-  0.00% )
     <not counted>      cpu_atom/branch-misses/u         #      nan %  branch_miss_rate         ( +-100.00% )  (0.00%)
     <not counted>      cpu_atom/branches/u              #      nan M/sec  branch_frequency     ( +-100.00% )  (0.00%)
     <not counted>      cpu_atom/cpu-cycles/u            #      nan GHz  cycles_frequency       ( +-100.00% )  (0.00%)
     <not counted>      cpu_atom/instructions/u          #      nan instructions  insn_per_cycle  ( +-100.00% )  (0.00%)
 TopdownL1 (cpu_core) #     13.9 %  tma_bad_speculation
                                                         #     11.9 %  tma_frontend_bound       ( +-  0.03% )
                                                         #     40.3 %  tma_backend_bound
                                                         #     33.9 %  tma_retiring             ( +-  0.03% )
 TopdownL1 (cpu_atom) #      nan %  tma_bad_speculation      ( +-100.00% )  (0.00%)
                                                         #      nan %  tma_backend_bound        ( +-100.00% )  (0.00%)
                                                         #      nan %  tma_frontend_bound       (0.00%)
                                                         #      nan %  tma_retiring             (0.00%)

       7.418958928 +- 0.052335158 seconds time elapsed  ( +-  0.71% )




with loops added in, Instructions: 2018981715

________________________________________________________
Executed in    4.52 secs    fish           external
   usr time    4.50 secs    0.00 millis    4.50 secs
   sys time    0.00 secs    1.18 millis    0.00 secs

with multiply loops condensed, we see about .6s shaved off:

Instructions: 1960765035

________________________________________________________
Executed in    3.92 secs    fish           external
   usr time    3.90 secs  581.00 micros    3.90 secs
   sys time    0.00 secs  441.00 micros    0.00 secs


 Performance counter stats for 'taskset -c 0 ./bf mb.bf' (5 runs):

                 0      context-switches:u               #      0.0 cs/sec  cs_per_second
                 0      cpu-migrations:u                 #      0.0 migrations/sec  migrations_per_second
               229      page-faults:u                    #     66.3 faults/sec  page_faults_per_second  ( +-  0.25% )
          3,454.78 msec task-clock:u                     #      nan CPUs  CPUs_utilized         ( +-  1.50% )
        64,216,579      cpu_core/branch-misses/u         #      0.6 %  branch_miss_rate         ( +-  0.42% )  (99.96%)
    10,289,753,630      cpu_core/branches/u              #   2978.4 M/sec  branch_frequency     ( +-  0.01% )  (99.96%)
    15,224,498,383      cpu_core/cpu-cycles/u            #      4.4 GHz  cycles_frequency       ( +-  0.12% )  (99.96%)
    43,575,386,069      cpu_core/instructions/u          #      2.9 instructions  insn_per_cycle  ( +-  0.01% )  (99.96%)
                 0      cpu_atom/branch-misses/u         #      nan %  branch_miss_rate         (0.01%)
       109,306,236      cpu_atom/branches/u              #     31.6 M/sec  branch_frequency     ( +- 25.63% )  (0.04%)
       965,291,711      cpu_atom/cpu-cycles/u            #      0.3 GHz  cycles_frequency       ( +- 25.13% )  (0.04%)
       502,327,685      cpu_atom/instructions/u          #      0.5 instructions  insn_per_cycle  ( +- 25.71% )  (0.04%)
 TopdownL1 (cpu_core) #      8.7 %  tma_bad_speculation
                                                         #     40.7 %  tma_frontend_bound       ( +-  0.10% )  (99.96%)
                                                         #      3.5 %  tma_backend_bound
                                                         #     47.1 %  tma_retiring             ( +-  0.26% )  (99.96%)
 TopdownL1 (cpu_atom) #     26.7 %  tma_bad_speculation      ( +- 26.27% )  (0.03%)
                                                         #     56.3 %  tma_backend_bound        ( +- 27.75% )  (0.03%)
                                                         #      2.2 %  tma_frontend_bound       ( +-100.00% )  (0.00%)
                                                         #      nan %  tma_retiring             (0.00%)

       3.456135309 +- 0.051851670 seconds time elapsed  ( +-  1.50% )



Added JIT compilation:
 Performance counter stats for 'taskset -c 0 ./bf mb.bf' (5 runs):

                 0      context-switches:u               #      0.0 cs/sec  cs_per_second
                 0      cpu-migrations:u                 #      0.0 migrations/sec  migrations_per_second
               235      page-faults:u                    #    488.4 faults/sec  page_faults_per_second  ( +-  0.17% )
            481.21 msec task-clock:u                     #      nan CPUs  CPUs_utilized         ( +- 10.14% )
        11,814,638      cpu_core/branch-misses/u         #      0.9 %  branch_miss_rate         ( +-  0.27% )  (99.81%)
     1,332,486,075      cpu_core/branches/u              #   2769.0 M/sec  branch_frequency     ( +-  0.06% )  (99.81%)
     1,926,130,883      cpu_core/cpu-cycles/u            #      4.0 GHz  cycles_frequency       ( +-  0.10% )  (99.81%)
     4,570,753,851      cpu_core/instructions/u          #      2.4 instructions  insn_per_cycle  ( +-  0.06% )  (99.81%)
           586,340      cpu_atom/branch-misses/u         #      7.0 %  branch_miss_rate         ( +- 51.60% )  (0.19%)
        14,092,235      cpu_atom/branches/u              #     29.3 M/sec  branch_frequency     ( +- 28.53% )  (0.19%)
       123,373,958      cpu_atom/cpu-cycles/u            #      0.3 GHz  cycles_frequency       ( +- 25.22% )  (0.19%)
        67,380,300      cpu_atom/instructions/u          #      0.5 instructions  insn_per_cycle  ( +- 27.46% )  (0.19%)
 TopdownL1 (cpu_core) #     14.2 %  tma_bad_speculation
                                                         #     28.6 %  tma_frontend_bound       ( +-  0.12% )  (99.81%)
                                                         #     13.1 %  tma_backend_bound
                                                         #     44.1 %  tma_retiring             ( +-  0.13% )  (99.81%)
 TopdownL1 (cpu_atom) #      nan %  tma_bad_speculation      ( +- 43.69% )  (0.00%)
                                                         #      nan %  tma_backend_bound        ( +- 46.07% )  (0.00%)
                                                         #      nan %  tma_frontend_bound       ( +-100.00% )  (0.00%)
                                                         #      nan %  tma_retiring             (0.00%)

       0.481861345 +- 0.048775671 seconds time elapsed  ( +- 10.12% )
Pushed number of instructions per bytecode operation from 26 -> 3
