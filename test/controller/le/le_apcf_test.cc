/*
 * Copyright 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>

#include <cstdint>

#include "hci/address.h"
#include "model/controller/le_controller.h"
#include "packets/hci_packets.h"

namespace rootcanal {

using namespace bluetooth::hci;

class LeApcfTest : public ::testing::Test {
public:
  LeApcfTest() {
    properties_.le_apcf_filter_list_size = 2;
    properties_.le_apcf_num_of_tracked_advertisers = 4;
  }

  ~LeApcfTest() override = default;

protected:
  Address address_{0};
  ControllerProperties properties_{};
  LeController controller_{address_, properties_};
};

TEST_F(LeApcfTest, Enable) {
  ASSERT_EQ(controller_.LeApcfEnable(true), ErrorCode::SUCCESS);
  ASSERT_EQ(controller_.LeApcfEnable(false), ErrorCode::SUCCESS);
}

TEST_F(LeApcfTest, SetFilteringParametersLifecycle) {
  uint8_t spaces = 0;

  ASSERT_EQ(controller_.LeApcfAddFilteringParameters(0, 0, 0, 0, 129, DeliveryMode::IMMEDIATE, 0, 0,
                                                     0, 0, 0, &spaces),
            ErrorCode::SUCCESS);
  EXPECT_EQ(spaces, 1u);

  // Duplicate filter_index.
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(0, 0, 0, 0, 129, DeliveryMode::IMMEDIATE, 0, 0,
                                                     0, 0, 0, &spaces),
            ErrorCode::INVALID_HCI_COMMAND_PARAMETERS);

  ASSERT_EQ(controller_.LeApcfAddFilteringParameters(1, 0, 0, 1, 129, DeliveryMode::IMMEDIATE, 0, 0,
                                                     0, 0, 0, &spaces),
            ErrorCode::SUCCESS);
  EXPECT_EQ(spaces, 0u);

  EXPECT_EQ(controller_.LeApcfDeleteFilteringParameters(2, &spaces), ErrorCode::UNKNOWN_CONNECTION);

  ASSERT_EQ(controller_.LeApcfDeleteFilteringParameters(0, &spaces), ErrorCode::SUCCESS);
  EXPECT_EQ(spaces, 1u);
  EXPECT_EQ(controller_.LeApcfDeleteFilteringParameters(0, &spaces), ErrorCode::UNKNOWN_CONNECTION);

  ASSERT_EQ(controller_.LeApcfClearFilteringParameters(&spaces), ErrorCode::SUCCESS);
  EXPECT_EQ(spaces, 2u);
}

TEST_F(LeApcfTest, SetFilteringParametersValidation) {
  uint8_t spaces = 0;

  // Out-of-bounds filter_index.
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(2, 0, 0, 0, 129, DeliveryMode::IMMEDIATE, 0, 0,
                                                     0, 0, 0, &spaces),
            ErrorCode::INVALID_HCI_COMMAND_PARAMETERS);

  // Reserved feature_selection bit (bit 9).
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(0, 1u << 9, 0, 0, 129, DeliveryMode::IMMEDIATE,
                                                     0, 0, 0, 0, 0, &spaces),
            ErrorCode::INVALID_HCI_COMMAND_PARAMETERS);

  // Unsupported Transport Discovery Data feature.
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(
                    0, static_cast<uint16_t>(ApcfFeatureSelection::TRANSPORT_DISCOVERY_DATA), 0, 0,
                    129, DeliveryMode::IMMEDIATE, 0, 0, 0, 0, 0, &spaces),
            ErrorCode::UNSUPPORTED_FEATURE_OR_PARAMETER_VALUE);

  // Invalid filter_logic_type (> 0x01).
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(0, 0, 0, 2, 129, DeliveryMode::IMMEDIATE, 0, 0,
                                                     0, 0, 0, &spaces),
            ErrorCode::INVALID_HCI_COMMAND_PARAMETERS);

  // Batched delivery mode is unsupported (total_scan_results_storage = 0).
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(0, 0, 0, 0, 129, DeliveryMode::BATCHED, 0, 0,
                                                     0, 0, 0, &spaces),
            ErrorCode::UNSUPPORTED_FEATURE_OR_PARAMETER_VALUE);

  // ONFOUND requires non-zero tracking entries within total tracking capacity.
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(0, 0, 0, 0, 129, DeliveryMode::ONFOUND, 1000,
                                                     1, 129, 10000, 0, &spaces),
            ErrorCode::INVALID_HCI_COMMAND_PARAMETERS);
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(0, 0, 0, 0, 129, DeliveryMode::ONFOUND, 1000,
                                                     1, 129, 10000, 5, &spaces),
            ErrorCode::MEMORY_CAPACITY_EXCEEDED);

  ASSERT_EQ(controller_.LeApcfAddFilteringParameters(0, 0, 0, 0, 129, DeliveryMode::ONFOUND, 1000,
                                                     1, 129, 10000, 3, &spaces),
            ErrorCode::SUCCESS);
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(1, 0, 0, 0, 129, DeliveryMode::ONFOUND, 1000,
                                                     1, 129, 10000, 2, &spaces),
            ErrorCode::MEMORY_CAPACITY_EXCEEDED);
  EXPECT_EQ(controller_.LeApcfAddFilteringParameters(1, 0, 0, 0, 129, DeliveryMode::ONFOUND, 1000,
                                                     1, 129, 10000, 1, &spaces),
            ErrorCode::SUCCESS);
}

}  // namespace rootcanal
