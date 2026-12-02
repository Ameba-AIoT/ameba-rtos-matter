/*
 *    This module is a confidential and proprietary property of RealTek and
 *    possession or use of this module requires written permission of RealTek.
 *
 *    Copyright(c) 2026, Realtek Semiconductor Corporation. All rights reserved.
 *
 *    Licensed under the Apache License, Version 2.0 (the "License");
 *    you may not use this file except in compliance with the License.
 *    You may obtain a copy of the License at
 *
 *        http://www.apache.org/licenses/LICENSE-2.0
 *
 *    Unless required by applicable law or agreed to in writing, software
 *    distributed under the License is distributed on an "AS IS" BASIS,
 *    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *    See the License for the specific language governing permissions and
 *    limitations under the License.
 */
#pragma once

#include <app/data-model/Nullable.h>
#include <app/util/attribute-storage.h>
#include <app/util/endpoint-config-api.h>
#include <clusters/shared/Structs.h>
#include <lib/core/CHIPError.h>
#include <lib/core/DataModelTypes.h>
#include <lib/core/Optional.h>
#include <lib/support/CodeUtils.h>
#include <lib/support/Span.h>
#include <lib/support/logging/CHIPLogging.h>

#if (MAX_ENDPOINT_COUNT > 2)
#define AMEBA_MATTER_ENDPOINT_TAGLIST 1
#else
#define AMEBA_MATTER_ENDPOINT_TAGLIST 0
#endif

namespace chip {
namespace app {
namespace taglist {

using SemanticTag = Clusters::Globals::Structs::SemanticTagStruct::Type;

/** The Descriptor cluster reports at most six tags per endpoint. */
constexpr size_t kMaxTagsPerEndpoint = 6;

/** Semantic tag namespace 0x10 "Common Area" of the Matter core specification. */
constexpr uint8_t kNamespaceCommonArea = 0x10;

/** Common Area tags are limited to 0x00 - 0x5F. */
constexpr uint8_t kMaxCommonAreaTag = 0x5F;

#if AMEBA_MATTER_ENDPOINT_TAGLIST

static_assert(MAX_ENDPOINT_COUNT <= kMaxCommonAreaTag + 1, "an endpoint index has to fit in a Common Area tag");

// SetTagList() keeps a reference to the list it is handed, so the default tag
// of every endpoint lives in static storage, indexed by endpoint index.
inline SemanticTag sDefaultTags[MAX_ENDPOINT_COUNT];

inline CHIP_ERROR installDefaultTag(uint16_t endpointIndex, EndpointId endpoint)
{
    SemanticTag &tag = sDefaultTags[endpointIndex];

    tag.mfgCode.SetNull();
    tag.namespaceID = kNamespaceCommonArea;
    tag.tag         = static_cast<uint8_t>(endpointIndex);
    tag.label.ClearValue();

    return SetTagList(endpoint, Span<const SemanticTag>(&tag, 1));
}

#endif /* AMEBA_MATTER_ENDPOINT_TAGLIST */

} // namespace taglist

/**
 * @brief Tag every enabled endpoint, endpoint 0 included, with a default
 *        semantic tag list. Disabled endpoints are skipped.
 *
 *        Has to run once the endpoints are configured, otherwise a controller
 *        may already have read the Descriptor cluster of an untagged endpoint:
 *        the cluster fetches the tag list on the first read and keeps it.
 *
 * @return CHIP_NO_ERROR on success or when the build has no endpoint TagList
 *         support, the first error from a failing endpoint otherwise.
 */
inline CHIP_ERROR ameba_matter_taglist_init()
{
#if AMEBA_MATTER_ENDPOINT_TAGLIST
    CHIP_ERROR result = CHIP_NO_ERROR;

    // emberAfEndpointCount() is the capacity of the endpoint table, not the
    // number of enabled endpoints, and enabled endpoints are not necessarily
    // contiguous (a disabled placeholder endpoint, or a skipped dynamic index,
    // leaves a hole), so walk the whole table.
    for (uint16_t endpointIndex = 0; endpointIndex < MAX_ENDPOINT_COUNT; endpointIndex++) {
        if (!emberAfEndpointIndexIsEnabled(endpointIndex)) {
            continue;
        }

        EndpointId endpoint = emberAfEndpointFromIndex(endpointIndex);
        CHIP_ERROR err      = taglist::installDefaultTag(endpointIndex, endpoint);
        if (err != CHIP_NO_ERROR) {
            ChipLogError(DeviceLayer, "Failed to set the tag list of endpoint 0x%04x: %" CHIP_ERROR_FORMAT, endpoint, err.Format());
            if (result == CHIP_NO_ERROR) {
                result = err;
            }
        }
    }

    return result;
#else
    return CHIP_NO_ERROR;
#endif
}

/**
 * @brief Give an endpoint a default, distinct semantic tag list.
 *        Dynamic endpoints call this from Endpoint::enableEndpoint(), because
 *        adding one can take the device past two endpoints after
 *        ameba_matter_taglist_init() has run.
 *
 * @param endpoint  The target endpoint, which has to be enabled already.
 *
 * @return CHIP_NO_ERROR on success or when the build has no endpoint TagList
 *         support, CHIP_ERROR_INVALID_ARGUMENT if the endpoint is unknown or
 *         disabled.
 */
inline CHIP_ERROR ameba_matter_taglist_set_default(EndpointId endpoint)
{
#if AMEBA_MATTER_ENDPOINT_TAGLIST
    uint16_t endpointIndex = emberAfIndexFromEndpoint(endpoint);
    VerifyOrReturnError(endpointIndex != kEmberInvalidEndpointIndex, CHIP_ERROR_INVALID_ARGUMENT);

    return taglist::installDefaultTag(endpointIndex, endpoint);
#else
    (void) endpoint;
    return CHIP_NO_ERROR;
#endif
}

/**
 * @brief Install a caller-provided semantic tag list on an endpoint, replacing
 *        the default one.
 *
 *        The Descriptor cluster only keeps a reference to the list, so
 *        @p tagList has to stay valid for as long as the endpoint exists.
 *
 * @param endpoint  The target endpoint, which has to be enabled already.
 * @param tagList   The tags backing the TagList attribute, 1 to 6 entries.
 *
 * @return CHIP_NO_ERROR on success, CHIP_ERROR_INVALID_ARGUMENT on a bad
 *         argument or an unknown endpoint, CHIP_ERROR_NOT_IMPLEMENTED when the
 *         build has no endpoint TagList support.
 */
inline CHIP_ERROR ameba_matter_taglist_set(EndpointId endpoint, Span<const taglist::SemanticTag> tagList)
{
#if AMEBA_MATTER_ENDPOINT_TAGLIST
    VerifyOrReturnError(!tagList.empty() && tagList.size() <= taglist::kMaxTagsPerEndpoint, CHIP_ERROR_INVALID_ARGUMENT);

    return SetTagList(endpoint, tagList);
#else
    (void) endpoint;
    (void) tagList;
    return CHIP_ERROR_NOT_IMPLEMENTED;
#endif
}

} // namespace app
} // namespace chip
