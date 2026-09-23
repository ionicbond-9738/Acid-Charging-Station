#pragma once

#include "generated/messages/v1/message.pb.h"

namespace acid::cereal
{
    namespace generated
    {
        using DataProto = acid_cereal_generated_DataProto;
        using MessageTypeProto = acid_cereal_generated_ProtoMessageTypeProto;

        constexpr DataProto DataProto_init_zero =
            acid_cereal_generated_DataProto_init_zero;

        constexpr size_t DataProto_size =
            acid_cereal_generated_DataProto_size;

        extern const pb_msgdesc_t *DataProto_fields;
    }

    void Begin();
    void Send(generated::DataProto data);
    generated::DataProto Read();
}
