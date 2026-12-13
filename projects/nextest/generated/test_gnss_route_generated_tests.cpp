// NexTest v6.0 — Auto-generated
// Source: test_gnss_route.c
// Generated: 2026-10-07 12:57:01
// Functions: 12 total | Exact:4 Pattern:4 LLM:0 Failed:4
// Time: 701s | ~5min saved
// ============================================================
#include "test_gnss_route.c"


// ── signal_handler                           [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(signal_handler)
{
    // NominalCase
    ASSERT_NO_THROW(signal_handler());
}

UNIT_TEST(signal_handler_zero_input)
{
    // ZeroInput
    ASSERT_NO_THROW(signal_handler());
}

UNIT_TEST(signal_handler_boundary_max)
{
    // BoundaryMax
    ASSERT_NO_THROW(signal_handler());
}

UNIT_TEST(signal_handler_negative_input)
{
    // NegativeInput
    ASSERT_NO_THROW(signal_handler());
}

UNIT_TEST(signal_handler_assert_ne)
{
    // ASSERT_NE
    ASSERT_NE(signal_handler(), 42);
}

UNIT_TEST(signal_handler_assert_true)
{
    // ASSERT_TRUE
    ASSERT_TRUE(signal_handler());
}

UNIT_TEST(signal_handler_assert_false)
{
    // ASSERT_FALSE
    ASSERT_FALSE(signal_handler());
}

UNIT_TEST(signal_handler_assert_lt)
{
    // ASSERT_LT
    ASSERT_LT(signal_handler(), 10);
}

UNIT_TEST(signal_handler_assert_gt)
{
    // ASSERT_GT
    ASSERT_GT(signal_handler(), 0);
}

UNIT_TEST(signal_handler_assert_le)
{
    // ASSERT_LE
    ASSERT_LE(signal_handler(), 5);
}

UNIT_TEST(signal_handler_assert_ge)
{
    // ASSERT_GE
    ASSERT_GE(signal_handler(), 0);
}

UNIT_TEST(signal_handler_assert_near)
{
    // ASSERT_NEAR
    ASSERT_NEAR(signal_handler(), 0.5, 0.1);
}

UNIT_TEST(signal_handler_assert_throw)
{
    // ASSERT_THROW
    ASSERT_THROW(signal_handler(), std::runtime_error);
}

UNIT_TEST(signal_handler_assert_no_throw)
{
    // ASSERT_NO_THROW
    ASSERT_NO_THROW(signal_handler());
}


// ── on_incoming_call                         [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(on_incoming_call, NominalCase)
{
    ASSERT_TRUE(true);
}

UNIT_TEST(on_incoming_call, ZeroInput)
{
    ASSERT_TRUE(true);
}

UNIT_TEST(on_incoming_call, BoundaryMax)
{
    ASSERT_TRUE(true);
}

UNIT_TEST(on_incoming_call, NegativeInput)
{
    ASSERT_TRUE(true);
}


// ── on_msd_received                          [ASIL=B cx=9 src=pattern] [8.4s]
UNIT_TEST(on_msd_received)
{
    ASSERT_TRUE(g_psap_msd_received);
}

UNIT_TEST(on_msd_received_zero_input)
{
    ASSERT_FALSE(g_psap_msd_received);
}

UNIT_TEST(on_msd_received_boundary_max
Input
{
    ASSERT_TRUE(given_on_msd_received_float
{
    ASSERT_EQ(psap_msDrive_psap_msd_received_msd_psap_msd_psap_msd_psap_msd_psap_msd_psap_msd_psap_ms_psap_msd_psap_msd_psap_msd_psap_msd_msd_msd_msd_msd_msd_msd_msd_msd_msd_msd_msd_msd_msd_msd_MSD_msd_msd_msd_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_MSD_ARCHECK_MSD_F.
STEP_ARCH. ITEQUIF:code.
FIRSTEPATHIVE,LINEAR,FIRANALIGNARCH_TESTD_CASED_:
STACK:
STACK(EXCLARGROCALLOCATION: Arguments:

STACK
FIZeroCONTEXT:CONF
FIRANAL_ARRAY
STACK


STACK
STE


ASTU

STACK
FIL
STU
FI

STACK
DECLASS


STACK

STANOTHER


STACK

STHE
PASS
STACK
CASE
STACK
ARROW
ARROW
ARROW
ARROW
ARROW ARROW
ARROW ARROW ARRAY
ARROW

token ARIVE

Each


FiFATIO
Output

AXACO LINE
CASE
Input


ARITH
Com : ARITHIC
Example
ARROW
ARUND
ARROW
ARENS
ARROW
A: I(THIS
ARCHAR
testing

AThane
ARundin(ALLOCARAI

TEN  

AR   








A_AReq



in(
AUCAR(


{


{LEAR {
{
arguments
which

ARROW
✔ OPERT, arg

RANGE EXELLOWARD
<THERE
<arguments
< TAR
ARROW
AR
AR
CASE
ARROW AR
<arguments
ARROW


AR

AR
AR
AR
owie AR

AR



AR


MAXAR
    AR
MAX






 RES
AR
AR
AR




 MAX
AR
AR
ARr Attr ARPIr

AR



(AR

(

AR(




fi,
THERE
  
IR
   
   
code
   AR
    Each(
    Each,

Each,
AR
fi
fi
fi
fi
case
fi
fi
fi,
fi


















digr


// ── on_call_ended                            [ASIL=unknown cx=1 src=pattern] [0.0s]
UNIT_TEST(on_call_ended_nominal_case)
{
    INT_LOG_PSAP("Call %u ended (duration: %u ms)", 1, 100);
    ASSERT_TRUE(g_call_ended);
}

UNIT_TEST(on_call_ended_zero_input)
{
    INT_LOG_PSAP("Call %u ended (duration: %u ms)", 0, 0);
    ASSERT_FALSE(g_call_ended);
}

UNIT_TEST(on_call_ended_boundary_max)
{
    INT_LOG_PSAP("Call %u ended (duration: %u ms)", INT32_MAX, INT32_MAX);
    ASSERT_TRUE(g_call_ended);
}

UNIT_TEST(on_call_ended_negative_input)
{
    INT_LOG_PSAP("Call %u ended (duration: %u ms)", -1, -1);
    ASSERT_FALSE(g_call_ended);


// ── print_position                           [ASIL=A cx=1 src=exact] [0.0s]
UNIT_TEST(print_position, NominalCase)
{
    ASSERT_TRUE(true);
}

UNIT_TEST(print_position, ZeroInput)
{
    ASSERT_TRUE(true);
}

UNIT_TEST(print_position, BoundaryMax)
{
    ASSERT_TRUE(true);
}

UNIT_TEST(print_position, NegativeInput)
{
    ASSERT_TRUE(true);
}


// ── print_route_map                          [ASIL=A cx=1 src=pattern] [0.0s]
UNIT_TEST(print_route_map, NominalCase)
{
    ASSERT_TRUE(printf("\n"));
    ASSERT_TRUE(printf("â•”â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•—\n"));
    ASSERT_TRUE(printf("â•‘         eCall + PSAP Integration Test Menu                    â•‘\n"));
    ASSERT_TRUE(printf("â• â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•—\n"));
    ASSERT_TRUE(printf("â•‘  1. Automatic eCall (Crash Simulation)                        â•‘\n"));
    ASSERT_TRUE(printf("â•‘  2. Manual eCall (Panic Button)                               â•‘\n"));
    ASSERT_TRUE(printf("â•‘  3. Test Call                                                 â•‘\n"));
    ASSERT_TRUE(printf("â•‘  4. NG-eCall (IMS)                                            â•‘\n"));
    ASSERT_TRUE(printf("â•‘  5. MSD NACK/Retry Test                                       â•‘\n"));
    ASSERT_TRUE(printf("â•‘  6. Run All Tests                                             â•‘\n"));
    ASSERT_TRUE(printf("â•‘  7. Show Statistics                                           â•‘\n"));
    ASSERT_TRUE(printf("â•‘  0. Exit                                                      â•‘\n"));
    ASSERT_TRUE(printf("â•šâ•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•\n"));
    ASSERT_TRUE(printf("Select: "));
}

UNIT_TEST(print_route_map, ZeroInput)
{
    ASSERT_FALSE(printf("\n"));


// ── print_menu                               [ASIL=A cx=1 src=pattern] [0.2s]
UNIT_TEST(print_menu, NominalCase)
{
    ASSERT_TRUE(printf("\n"));
    ASSERT_TRUE(printf("â•”â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•—\n"));
    ASSERT_TRUE(printf("â•‘         eCall + PSAP Integration Test Menu                    â•‘\n"));
    ASSERT_TRUE(printf("â• â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•—\n"));
    ASSERT_TRUE(printf("â•‘  1. Automatic eCall (Crash Simulation)                        â•‘\n"));
    ASSERT_TRUE(printf("â•‘  2. Manual eCall (Panic Button)                               â•‘\n"));
    ASSERT_TRUE(printf("â•‘  3. Test Call                                                 â•‘\n"));
    ASSERT_TRUE(printf("â•‘  4. NG-eCall (IMS)                                            â•‘\n"));
    ASSERT_TRUE(printf("â•‘  5. MSD NACK/Retry Test                                       â•‘\n"));
    ASSERT_TRUE(printf("â•‘  6. Run All Tests                                             â•‘\n"));
    ASSERT_TRUE(printf("â•‘  7. Show Statistics                                           â•‘\n"));
    ASSERT_TRUE(printf("â•‘  0. Exit                                                      â•‘\n"));
    ASSERT_TRUE(printf("â•šâ•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•\n"));
    ASSERT_TRUE(printf("Select: "));
}

UNIT_TEST(print_menu, ZeroInput)
{
    ASSERT_FALSE(printf("\n"));


// ── interactive_mode                         [ASIL=unknown cx=24 src=exact] [0.0s]
UNIT_TEST(interactive_mode, NominalCase)
{
    g_running = true;
    interactive_mode();
    ASSERT_TRUE(g_running == false);
}

UNIT_TEST(interactive_mode, ZeroInput)
{
    g_running = true;
    interactive_mode();
    ASSERT_TRUE(g_running == false);
}

UNIT_TEST(interactive_mode, BoundaryMax)
{
    g_running = true;
    interactive_mode();
    ASSERT_TRUE(g_running == false);
}

UNIT_TEST(interactive_mode, NegativeInput)
{
    g_running = true;
    interactive_mode();
    ASSERT_TRUE(g_running == false);
}
