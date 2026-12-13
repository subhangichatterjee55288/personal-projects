#include "test.cpp"

// ── updatePrecondition
TEST_F(SecuredActuationTest, updatePrecondition_Ready)
{
    _mEthStatus = EMC_ETH_STATE_ENABLED;
    _mIsSomeipInitialized = true;
    _mTcuStatus = VALID_TCU_STATUS;
    updatePrecondition(PRECONDITION_TCU_STATUS_CHANGED);
    ASSERT_TRUE(_mIsPreconditionReady);
}

TEST_F(SecuredActuationTest, updatePrecondition_notReady)
{
    _mEthStatus = EMC_ETH_STATE_DISABLED;
    updatePrecondition(PRECONDITION_TCU_STATUS_CHANGED);
    ASSERT_FALSE(_mIsPreconditionReady);
}

TEST_F(SecuredActuationTest, updatePrecondition_Ready__mETHStatus_disabled)
{
    _mEthStatus = EMC_ETH_STATE_DISABLED;
    _mIsSomeipInitialized = true;
    updatePrecondition(0);
    ASSERT_FALSE(_mIsPreconditionReady);
}

TEST_F(SecuredActuationTest, updatePrecondition_Ready__mIsSomeipInitialized_false)
{
    _mEthStatus = EMC_ETH_STATE_ENABLED;
    _mIsSomeipInitialized = false;
    updatePrecondition(0);
    ASSERT_FALSE(_mIsPreconditionReady);
}

TEST_F(SecuredActuationTest, updatePrecondition_Ready__mTcuStatus_Off)
{
    _mEthStatus = EMC_ETH_STATE_ENABLED;
    _mIsSomeipInitialized = true;
    _mTcuStatus = INVALID_TCU_STATUS;
    updatePrecondition(0);
    ASSERT_FALSE(_mIsPreconditionReady);
}

// ── NotifySOMEIPReadyevent
TEST_F(SecuredActuationTest, NotifySOMEIPReadyevent_test)
{
    ASSERT_NO_THROW(NotifySOMEIPReadyevent());
}

// ── IsSomeIpReady
TEST_F(SecuredActuationTest, IsSomeIpReady_PreConReady_IsSomeIpOn)
{
    _pTCUStMgrClientPtr = &mockTCUClient;
    EXPECT_CALL(mockTCUClient, aivc_tcuSTM_getPowerMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(VALID_TCU_STATUS), Return(E_TCUSTM_RET_SUCCESS)));
    IsSomeIpReady();
    ASSERT_TRUE(_mIsPreconditionReady);
}

TEST_F(SecuredActuationTest, IsSomeIpReady_PreConNoReady_IsSomeIpOn_False)
{
    _pTCUStMgrClientPtr = nullptr;
    IsSomeIpReady();
    ASSERT_FALSE(_mIsPreconditionReady);
}

// ── setSecuredActuationPtr
TEST_F(SecuredActuationTest, setSecuredActuationPtr_valid)
{
    SecuredActuation_Client_ptr = new SecuredActuation_Client();
    ISecuredActuation::Ptr ptr = std::make_shared<MockSecuredActuation>();
    setSecuredActuationPtr(ptr);
    ASSERT_EQ(SecuredActuation_Client_ptr->SecuredActuation_Client_internal_ptr, ptr);
}

TEST_F(SecuredActuationTest, setSecuredActuationPtr_null)
{
    SecuredActuation_Client_ptr = nullptr;
    ISecuredActuation::Ptr ptr = std::make_shared<MockSecuredActuation>();
    setSecuredActuationPtr(ptr);
    SUCCEED(); // should not crash
}